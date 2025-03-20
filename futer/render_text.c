#include "futer.h"
#include "os.h"
#include "fucros.h"
#include "hershey.h"
#include "font.h"
#include "lut.h"

futer_font_hershey_glyph_t **futer_render_text_utf8_to_glyphpp(
    futer_string_t *text, futer_font_hershey_t *font
) {
    futer_font_hershey_glyph_t **ret;
    int i;

    calloc_and_check(
        ret, text->len + 1, sizeof(futer_font_hershey_glyph_t *)
    );

    for (i = 0; i < text->len - 1; i++) {
        if (text->bytes[i] >= 0x41 && text->bytes[i] <= 0x5a) {
            if (font->uc) {
                /* ABC */
                ret[i] = font->uc->glyphs[text->bytes[i] - 0x41];
            }
        } else if (text->bytes[i] >= 0x30 && text->bytes[i] <= 0x39) {
            /* numeral */
            if (font->numerals) {
                ret[i] = font->numerals->glyphs[text->bytes[i] - 0x30];
            }
        } else if (text->bytes[i] >= 0x61 && text->bytes[i] <= 0x7a) {
            /* abc */
            if (font->lc) {
                ret[i] = font->lc->glyphs[text->bytes[i] - 0x61];
            } else if (font->uc) {
                ret[i] = font->uc->glyphs[text->bytes[i] - 0x61];
            }
        } else if (text->bytes[i] == 0x20) {
            ret[i] = futer_font_hershey_space;
        } else if (text->bytes[i] == 0x0a) {
            ret[i] = futer_font_hershey_newline;
        } else {
            const unicode_hershey_map_t *uhmp;

            uhmp = &hershey_special_map[0];
            while ((*uhmp).c != 0) {
                if ((*uhmp).c == text->bytes[i])
                    ret[i] =
                        futer_font_hershey_glyph_get_by_glyph_index(
                            (*uhmp).gi
                        );
                uhmp++;
            }
        }
        if (!ret[i]) ret[i] = futer_font_hershey_unmapped;
    }

    i++;

    ret[i] = futer_font_hershey_end_of_string;

    return ret;
}

futer_extents *futer_extents_new(void) {
    futer_extents *ret;

    calloc_and_check(ret, 1, sizeof(futer_extents));

    OF_FUTYPE(ret, FUTYPE_EXTENTS);

    return ret;
}

futer_extents *futer_render_text_get_real_extents(
    futer_string_t *text, futer_font_hershey_t *font,
    futer_scale_factor_t scale
) {
    futer_font_hershey_glyph_t **glyfpp;
    int32_t lineright, linepos, lineno, linedown;
    futer_extents *ret;

    glyfpp    = futer_render_text_utf8_to_glyphpp(text, font);

    ret       = futer_extents_new();

    lineright = 0;
    linedown  = 0;
    lineno    = 0;
    linepos   = 0;

    if (glyfpp[0]) {
        ret->left = glyfpp[0]->left;
        lineright = ret->right = glyfpp[0]->right;
        ret->up                = glyfpp[0]->up;
        ret->down              = glyfpp[0]->down;
    }

    linepos++;

    for (int i = 1; i < text->len; i++) {
        if (!glyfpp[i] || glyfpp[i] == futer_font_hershey_space) {
            lineright += HERSHEY_SPACE_WIDTH;
            continue;
        } else if (glyfpp[i] == futer_font_hershey_newline) {
            /* first position of something that's not the first line */
            linepos = 0;
            ret->down += font->lineheight;
            if (lineright > ret->right) ret->right = lineright;
            lineright = 0;
        } else if (linepos == 0) {
            linedown = glyfpp[i]->down;
            if (glyfpp[i]->left < ret->left)
                ret->left = glyfpp[i]->left;
            lineright = glyfpp[i]->right;
            lineno++;
        } else {
            lineright += glyfpp[i]->extent_width;

            if (lineno == 0 && glyfpp[i]->up < ret->up)
                ret->up = glyfpp[i]->up;

            if (glyfpp[i]->down > linedown) linedown = glyfpp[i]->down;
        }

        if (glyfpp[i]->meta->segments)
            ret->nsegments += glyfpp[i]->meta->segments->nsegments;

        linepos++;
    }

    if (lineright > ret->right) ret->right = lineright;

    ret->down += linedown;

    ret->up     = ret->up * scale / FUTER_BASE_SCALE;
    ret->down   = ret->down * scale / FUTER_BASE_SCALE;
    ret->left   = ret->left * scale / FUTER_BASE_SCALE;
    ret->right  = ret->right * scale / FUTER_BASE_SCALE;

    ret->width  = ret->right - ret->left;
    ret->height = ret->down - ret->up;

    free(glyfpp);

    return ret;
}

futer_primitives_t *futer_render_text(
    futer_string_t *text, futer_font_hershey_t *font,
    xcb_gcontext_t *pen, uint16_t scale, int16_t x, int16_t y
) {
    futer_uint8_lut_state *lut;
    futer_font_hershey_glyph_t **glyfpp;
    futer_primitives_t *ret;
    futer_polysegment_t *polysegp;
    int16_t xoff, yoff;

    lut = (futer_uint8_lut_state *) futer_lut_manager(
        1, scale, FUTER_LUT_LIN
    );

    glyfpp        = futer_render_text_utf8_to_glyphpp(text, font);

    xoff          = 0;
    yoff          = 0;

    ret           = futer_primitives_new(1);

    polysegp      = futer_polysegment_new(256);
    polysegp->pen = pen;

#ifdef FUTER_DEBUG_RENDER_TEXT
    {
        char *strp;
        strp = FUPRINT(text);
        debugprintf(D_FONT "rendering: %s\n", strp);
        free(strp);
    }
#endif

    for (int i = 0; i < text->len - 1; i++) {
        if (!glyfpp[i]) {
            debugprintf(
                D_FONT "null glyph for %c (0x%02x)!\n",
                text->bytes[i],
                text->bytes[i]
            );
        } else if (glyfpp[i] == futer_font_hershey_unmapped) {
            if (isprint(text->bytes[i]))
                debugprintf(
                    D_FONT "unmapped character %c (%d)\n",
                    text->bytes[i],
                    text->bytes[i]
                );
            else
                debugprintf(
                    D_FONT "unmapped non-printable character (%d)\n",
                    text->bytes[i]
                );
        } else if (glyfpp[i] == futer_font_hershey_newline) {
            yoff += LUT8(lut, font->lineheight);
            xoff = 0;
        } else if (glyfpp[i] == futer_font_hershey_space) {
            xoff += LUT8(lut, font->em / 2);
        } else {
#if 0
            xoff -= LUT8(lut, glyfpp[i]->left);
            for (int j = 0; j < glyfpp[i]->meta->npolylines; j++) {
                for (int k = 1;
                     k < glyfpp[i]->meta->polylines[j]->npoints;
                     k++) {
                    int16_t lx1, ly1, lx2, ly2;

                    lx1 = LUT8(
			       lut, glyfpp[i]->meta->polylines[j]->points[k]->x
			       );
                    ly1 = LUT8(
			       lut, glyfpp[i]->meta->polylines[j]->points[k]->y
			       );
                    lx2 = LUT8(
			       lut,
			       glyfpp[i]->meta->polylines[j]->points[k - 1]->x
			       );
                    ly2 = LUT8(
			       lut,
			       glyfpp[i]->meta->polylines[j]->points[k - 1]->y
			       );

                    futer_polysegment_add_segment(
						  polysegp,
						  lx1 + x + xoff,
						  ly1 + y + yoff,
						  lx2 + x + xoff,
						  ly2 + y + yoff
						  );
		}
	    }
#endif
        }
        xoff += LUT8(lut, glyfpp[i]->right);
    }
    futer_primitives_add(ret, (futer_primitive *) polysegp);

    free(glyfpp);

    return ret;
}

futer_primitives_t *futer_render_text_better(
    futer_string_t *text, futer_font_hershey_t *font, futer_rgb_t rgb,
    futer_line_width_t line_width, futer_transmogrifier_chain_t *chainp
) {

    futer_transmogrifier_args_t *argsp;
    futer_font_hershey_glyph_t **glyfpp;
    futer_primitives_t *ret, *glyphsegholderp;
    futer_polysegment_t *polysegp, *glyphsegp;
    int32_t *xoff, *yoff;

    argsp = futer_transmogrifier_args_new(
        FUTER_TRANSMOGRIFIER_OFFSET,
        (futer_transmogrifier_arg_t) 0,
        (futer_transmogrifier_arg_t) 0
    );

    if (!chainp) chainp = futer_transmogrifier_chain_new(argsp);
    else chainp->f->add(chainp, argsp);

    glyfpp          = futer_render_text_utf8_to_glyphpp(text, font);

    xoff            = &argsp->arg1.offset;
    yoff            = &argsp->arg2.offset;

    ret             = futer_primitives_new(1);
    glyphsegholderp = futer_primitives_new(1);

    chainp->f->set_input(chainp, glyphsegholderp);

    polysegp             = futer_polysegment_new(256);
    polysegp->rgb        = rgb;
    polysegp->line_width = line_width;

#ifdef FUTER_DEBUG_RENDER_TEXT
    {
        char *strp;
        strp = FUPRINT(text);
        debugprintf(D_FONT "rendering BETTER: %s\n", strp);
        free(strp);
    }
#endif

    for (int i = 0; i < text->len - 1; i++) {
        if (!glyfpp[i]) {
            debugprintf(
                D_FONT "null glyph for %c (0x%02x)!\n",
                text->bytes[i],
                text->bytes[i]
            );
        } else if (glyfpp[i] == futer_font_hershey_unmapped) {
            if (isprint(text->bytes[i]))
                debugprintf(
                    D_FONT "unmapped character %c (%d)\n",
                    text->bytes[i],
                    text->bytes[i]
                );
            else
                debugprintf(
                    D_FONT "unmapped non-printable character (%d)\n",
                    text->bytes[i]
                );
        } else if (glyfpp[i] == futer_font_hershey_newline) {
            *yoff += font->lineheight;
            *xoff = 0;
        } else if (glyfpp[i] == futer_font_hershey_space) {
            *xoff += font->em / 2;
        } else {
            *xoff -= glyfpp[i]->left;

            glyphsegp = futer_polysegment_new(
                glyfpp[i]->meta->segments->nsegments
            );

            glyphsegholderp->primitives[0] =
                (futer_primitive *) glyphsegp;
            glyphsegholderp->nprimitives = 1;

            for (int j = 0; j < glyfpp[i]->meta->segments->nsegments;
                 j++)
                futer_polysegment_add_segment(
                    glyphsegp,
                    glyfpp[i]->meta->segments->segments[j]->x1,
                    glyfpp[i]->meta->segments->segments[j]->y1,
                    glyfpp[i]->meta->segments->segments[j]->x2,
                    glyfpp[i]->meta->segments->segments[j]->y2
                );

            chainp->f->run(chainp);
            futer_polysegment_extend(polysegp, glyphsegp);
        }
        *xoff += glyfpp[i]->right;
    }
    futer_primitives_add(ret, (futer_primitive *) polysegp);

    chainp->f->del(chainp, argsp);

    free(argsp);
    free(glyfpp);

    return ret;
}

static void word_segments_to_text_segments(
    futer_polysegment_t *textpsp, futer_polysegment_t *wordpsp
) {
    futer_polysegment_extend(textpsp, wordpsp);
    futer_polysegment_clear(wordpsp);
}

static void new_line(
    futer_xy_t *xoff, futer_xy_t *yoff, futer_font_hershey_t *font
) {
    *yoff += font->lineheight;
    *xoff = 0;
}

/**
 * render text with predefined extents.
 *
 * @param futer_string_t *text the text to render
 * @param futer_font_hershey_t *font the font to use
 * @param futer_rgb_t rgb the rgb value to assign to resulting graphics primitives
 * @param futer_line_width_t line_width the line width to use
 * @param futer_extents_t *extentp pointer to the extents
 * @returns futer_primitives_t * the resulting graphics primitives
 */
futer_primitives_t *futer_render_text_to_extents(
    futer_string_t *text, futer_font_hershey_t *font, futer_rgb_t rgb,
    futer_line_width_t line_width, futer_extents *extentp
) {
    futer_font_hershey_glyph_t **glyphp;
    futer_string_index_t curchar;
    futer_primitives_t *ret;
    futer_polysegment_t *textpsp, *wordpsp;
    futer_xy_t xoff, yoff;

    glyphp              = futer_render_text_utf8_to_glyphpp(text, font);

    ret                 = futer_primitives_new(1);

    xoff                = 0;
    yoff                = 0;
    curchar             = 0;

    textpsp             = futer_polysegment_new(256);
    textpsp->rgb        = rgb;
    textpsp->line_width = line_width;

    wordpsp             = futer_polysegment_new(1);

#ifdef FUTER_DEBUG_RENDER_TEXT
    {
        char *strp;
        strp = FUPRINT(text);
        debugprintf(D_FONT "rendering to extents: %s\n", strp);
        free(strp);
    }
#endif

    while (1) {
        if (!glyphp[curchar]) {
            debugprintf(
                D_FONT "null glyph for %c (0x%02x)!\n",
                text->bytes[curchar],
                text->bytes[curchar]
            );
        } else if (glyphp[curchar] == futer_font_hershey_unmapped) {
            if (isprint(text->bytes[curchar]))
                debugprintf(
                    D_FONT "unmapped character %c (%d)\n",
                    text->bytes[curchar],
                    text->bytes[curchar]
                );
            else
                debugprintf(
                    D_FONT "unmapped non-printable character (%d)\n",
                    text->bytes[curchar]
                );
        } else if (glyphp[curchar] == futer_font_hershey_newline) {
            new_line(&xoff, &yoff, font);

            if (wordpsp->nsegments)
                word_segments_to_text_segments(textpsp, wordpsp);
        } else if (glyphp[curchar] == futer_font_hershey_space) {
            xoff += font->em / 2;
            if (wordpsp->nsegments)
                word_segments_to_text_segments(textpsp, wordpsp);
        } else {
            xoff -= glyphp[curchar]->left;

            for (int j = 0;
                 j < glyphp[curchar]->meta->segments->nsegments;
                 j++)
                futer_polysegment_add_segment(
                    wordpsp,
                    glyphp[curchar]->meta->segments->segments[j]->x1,
                    glyphp[curchar]->meta->segments->segments[j]->y1,
                    glyphp[curchar]->meta->segments->segments[j]->x2,
                    glyphp[curchar]->meta->segments->segments[j]->y2
                );
        }
        xoff += glyphp[curchar]->right;

        if (xoff > extentp->width) {
            new_line(&xoff, &yoff, font);
            curchar = futer_string_current_word_beginning(
                text, curchar, NULL
            );
        } else {
            curchar++;
        }
        if (curchar == text->len) break;
    }

    futer_primitives_add(ret, (futer_primitive *) textpsp);

    free(glyphp);

    return ret;
}
