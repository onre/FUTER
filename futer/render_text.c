#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"

const futer_font_hershey_glyph *futer_font_hershey_space         = NULL;
const futer_font_hershey_glyph *futer_font_hershey_end_of_string = NULL;

futer_size *futer_render_text_hershey_get_extents(futer_string *text,
                                                  uint16_t scale) {
    futer_font_hershey_glyph **hstr;
    futer_size *ret;

    hstr = futer_render_text_utf8_to_hershey(text);

    calloc_and_check(ret, 1, sizeof(futer_size));

    ret->width  = 0;
    ret->height = 0;

    for (int i = 0; i < text->len; i++) {
        if (!hstr[i] || hstr[i] == futer_font_hershey_space) {
            ret->width += HERSHEY_SPACE_WIDTH;
            continue;
        }

        ret->width += hstr[i]->extent_width;
        if (hstr[i]->extent_height > ret->height)
            ret->height = hstr[i]->extent_height;
    }

    return ret;
}

futer_font_hershey_glyph **
futer_render_text_utf8_to_hershey(futer_string *text) {
    futer_font_hershey_glyph **ret;
    futer_font_hershey *font;
    uint16_t *hina;
    int i;

    font = futer_font_hershey_get();

    calloc_and_check(hina, text->len, sizeof(uint16_t));
    calloc_and_check(ret, text->len,
                     sizeof(futer_font_hershey_glyph *));

    for (i = 0; i < text->len - 1; i++) {
        if (text->bytes[i] >= 0x41 && text->bytes[i] <= 0x5a)
            /* ABC */
            hina[i] = (uint16_t) text->bytes[i] + 24;
        else if (text->bytes[i] >= 0x30 && text->bytes[i] <= 0x39)
            /* numeral */
            hina[i] = (uint16_t) text->bytes[i] + 203;
        else if (text->bytes[i] >= 0x61 && text->bytes[i] <= 0x7a)
            /* abc */
            hina[i] = (uint16_t) text->bytes[i] + 69;
        else
            hina[i] = HERSHEY_SPACE;
    }

    i++;
    hina[i] = HERSHEY_END_OF_STRING;

    for (i = 0; i < text->len - 1; i++) {
        switch (hina[i]) {
        case HERSHEY_SPACE:
            ret[i] =
                (futer_font_hershey_glyph *) futer_font_hershey_space;
            break;
        case HERSHEY_END_OF_STRING:
            ret[i] = (futer_font_hershey_glyph *)
                futer_font_hershey_end_of_string;
            break;
        default:
            ret[i] = font->glyphs[hina[i]];
        }
    }

    free(hina);
    return ret;
}

futer_polyline **futer_render_text_hershey2(futer_string *text,
                                            xcb_gcontext_t *pen,
                                            uint16_t scale, int16_t x,
                                            int16_t y) {
    futer_font_hershey_glyph **glyfpp;
    futer_font_hershey *font;
    futer_polyline **target;
    int16_t xoff, polylinecount;
    int i, nth;

    glyfpp        = futer_render_text_utf8_to_hershey(text);

    font          = futer_font_hershey_get();

    nth           = 0;
    xoff          = 0;
    polylinecount = 0;

    for (i = 0; i < text->len; i++)
        if (glyfpp[i])
            polylinecount += glyfpp[i]->npolylines;

    polylinecount++;

    calloc_and_check(target, polylinecount + 1,
                     sizeof(futer_polyline *));

    for (i = 0; i < text->len; i++) {
        if (!glyfpp[i] || glyfpp[i] == futer_font_hershey_space) {
            xoff += HERSHEY_SPACE_WIDTH;
            continue;
        }
        xoff -= glyfpp[i]->left;
        for (int j = 0; j < glyfpp[i]->npolylines; j++) {
#if GLYFDEBUG
            dprintf(D_WTF "glyph for letter %c, polyline #%d\n",
                    text->bytes[i], j);
#endif
            target[nth] =
                futer_polyline_new(glyfpp[i]->polylines[j]->npoints);
            target[nth]->pen = pen;

            for (int k = 0; k < glyfpp[i]->polylines[j]->npoints; k++) {
                int16_t lx, ly;

                lx = glyfpp[i]->polylines[j]->points[k]->x;
                ly = glyfpp[i]->polylines[j]->points[k]->y;

                futer_polyline_add_point(target[nth], lx + x + xoff,
                                         ly + y);
#if GLYFDEBUG
                dprintf(D_PLZ "glyph polyline point --> %d, %d\n",
                        lx + x + xoff, ly + y);
#endif
            }
            nth++;
        }
        xoff += glyfpp[i]->right;
    }

    target[nth] = NULL;

    return target;
}

futer_primitives *futer_render_text_hershey(futer_string *text,
                                            xcb_gcontext_t *pen,
                                            uint16_t scale, int16_t x,
                                            int16_t y) {
    futer_font_hershey_glyph **glyfpp;
    futer_font_hershey *font;
    futer_primitives *ret;
    futer_polyline *plp;
    size_t polylinecount;
    int16_t xoff;

    glyfpp        = futer_render_text_utf8_to_hershey(text);

    font          = futer_font_hershey_get();

    xoff          = 0;
    polylinecount = 0;

    for (int i = 0; i < text->len; i++)
        if (glyfpp[i])
            polylinecount += glyfpp[i]->npolylines;

    ret = futer_primitives_new(polylinecount);

    for (int i = 0; i < text->len; i++) {
        if (!glyfpp[i] || glyfpp[i] == futer_font_hershey_space) {
            xoff += HERSHEY_SPACE_WIDTH;
            continue;
        }
        xoff -= glyfpp[i]->left;
        for (int j = 0; j < glyfpp[i]->npolylines; j++) {
#if GLYFDEBUG
            dprintf(D_WTF "glyph for letter %c, polyline #%d\n",
                    text->bytes[i], j);
#endif
            plp = futer_polyline_new(glyfpp[i]->polylines[j]->npoints);
            plp->pen = pen;

            for (int k = 0; k < glyfpp[i]->polylines[j]->npoints; k++) {
                int16_t lx, ly;

                lx = glyfpp[i]->polylines[j]->points[k]->x;
                ly = glyfpp[i]->polylines[j]->points[k]->y;

                futer_polyline_add_point(plp, lx + x + xoff, ly + y);
#if GLYFDEBUG
                dprintf(D_PLZ "glyph polyline point --> %d, %d\n",
                        lx + x + xoff, ly + y);
#endif
            }
            futer_primitives_add(ret, (futer_primitive *) plp);
        }
        xoff += glyfpp[i]->right;
    }

    return ret;
}
