#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"
#include "lut.h"

futer_font_hershey_glyph **
futer_render_text_utf8_to_glyphpp(futer_string *text,
                                  futer_font_hershey_superclass *font) {
    futer_font_hershey_glyph **ret;
    int i;

    calloc_and_check(ret, text->len + 1,
                     sizeof(futer_font_hershey_glyph *));

    for (i = 0; i < text->len - 1; i++) {
        if (text->bytes[i] >= 0x41 && text->bytes[i] <= 0x5a)
            /* ABC */
            ret[i] = font->uc->glyphs[text->bytes[i] - 0x41];
        else if (text->bytes[i] >= 0x30 && text->bytes[i] <= 0x39)
            /* numeral */
            ret[i] = font->numerals->glyphs[text->bytes[i] - 0x30];
        else if (text->bytes[i] >= 0x61 && text->bytes[i] <= 0x7a)
            /* abc */
            ret[i] = font->lc->glyphs[text->bytes[i] - 0x61];
        else if (text->bytes[i] == 0x20)
            /* space */
            ret[i] = futer_font_hershey_space;
        else
            /* todo: some sort of map for dots commas etc */
            ret[i] = futer_font_hershey_unmapped;
    }

    i++;

    ret[i] = futer_font_hershey_end_of_string;

    return ret;
}


futer_size *
futer_render_text_get_extents(futer_string *text,
                              futer_font_hershey_superclass *font,
                              uint16_t scale) {
    futer_uint8_lut_state *lut;
    futer_font_hershey_glyph **glyfpp;
    futer_size *ret;

    lut    = (futer_uint8_lut_state *) futer_lut_manager(1, scale);

    glyfpp = futer_render_text_utf8_to_glyphpp(text, font);

    calloc_and_check(ret, 1, sizeof(futer_size));

    ret->width  = 0;
    ret->height = 0;

    for (int i = 0; i < text->len; i++) {
        if (!glyfpp[i] || glyfpp[i] == futer_font_hershey_space) {
            ret->width += HERSHEY_SPACE_WIDTH;
            continue;
        }

        ret->width += glyfpp[i]->extent_width;
        /* TODO: fixme */
        if (glyfpp[i]->extent_height > ret->height)
            ret->height = glyfpp[i]->extent_height;
    }

    ret->width  = ret->width * scale / FUTER_BASE_SCALE;
    ret->height = ret->height * scale / FUTER_BASE_SCALE;

    free(glyfpp);

    return ret;
}

futer_primitives *futer_render_text(futer_string *text,
                                    futer_font_hershey_superclass *font,
                                    xcb_gcontext_t *pen, uint16_t scale,
                                    int16_t x, int16_t y) {
    futer_uint8_lut_state *lut;
    futer_font_hershey_glyph **glyfpp;
    futer_primitives *ret;
    futer_polyline *plp;
    size_t polylinecount;
    int16_t xoff;

    lut    = (futer_uint8_lut_state *) futer_lut_manager(1, scale);

    glyfpp = futer_render_text_utf8_to_glyphpp(text, font);

    xoff   = 0;
    polylinecount = 0;

    for (int i = 0; i < text->len; i++)
        if (glyfpp[i])
            polylinecount += glyfpp[i]->npolylines;

    ret = futer_primitives_new(polylinecount);

    for (int i = 0; i < text->len - 1; i++) {
        if (!glyfpp[i]) {
            dprintf(D_WTF "null glyph for %c (0x%02x)!\n",
                    text->bytes[i], text->bytes[i]);
            continue;
        }

        if (glyfpp[i] == futer_font_hershey_unmapped) {
            if (isprint(text->bytes[i]))
                dprintf(D_PLZ "unmapped character %c (%d)\n",
                        text->bytes[i], text->bytes[i]);
            else
                dprintf(D_PLZ "unmapped non-printable character (%d)\n",
                        text->bytes[i]);
            continue;
        }

        if (glyfpp[i] == futer_font_hershey_space) {
            xoff += LUT8(lut, font->em / 2);
            continue;
        }
        xoff -= LUT8(lut, glyfpp[i]->left);
        for (int j = 0; j < glyfpp[i]->npolylines; j++) {
#if GLYFDEBUG
            dprintf(D_WTF "glyph for letter %c, polyline #%d\n",
                    text->bytes[i], j);
#endif
            plp = futer_polyline_new(glyfpp[i]->polylines[j]->npoints);
            plp->pen = pen;

            for (int k = 0; k < glyfpp[i]->polylines[j]->npoints; k++) {
                int16_t lx, ly;

                lx = LUT8(lut, glyfpp[i]->polylines[j]->points[k]->x);
                ly = LUT8(lut, glyfpp[i]->polylines[j]->points[k]->y);

                futer_polyline_add_point(plp, lx + x + xoff, ly + y);
#if GLYFDEBUG
                dprintf(D_PLZ "glyph polyline point --> %d, %d\n",
                        lx + x + xoff, ly + y);
#endif
            }
            futer_primitives_add(ret, (futer_primitive *) plp);
        }
        xoff += LUT8(lut, glyfpp[i]->right);
    }

    free(glyfpp);

    return ret;
}
