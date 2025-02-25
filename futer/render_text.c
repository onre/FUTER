#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"
#include "lut.h"

const futer_font_hershey_glyph *futer_font_hershey_space         = NULL;
const futer_font_hershey_glyph *futer_font_hershey_end_of_string = NULL;

futer_size *futer_render_text_hershey_get_extents(futer_string *text,
                                                  uint16_t scale) {
    futer_uint8_lut_state *lut;
    futer_font_hershey_glyph **hstr;
    futer_size *ret;

    lut  = (futer_uint8_lut_state *) futer_lut_manager(1, scale);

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

    ret->width  = ret->width * scale / 0x80;
    ret->height = ret->height * scale / 0x80;

    return ret;
}

futer_font_hershey_glyph **
futer_render_text_utf8_to_hershey(futer_string *text) {
    futer_font_hershey_glyph **ret;
    futer_font_hershey *font;
    uint16_t *hina;
    int i;

    font = futer_font_hershey_get();

    calloc_and_check(hina, text->len + 1, sizeof(uint16_t));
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

futer_primitives *futer_render_text_hershey(futer_string *text,
                                            xcb_gcontext_t *pen,
                                            uint16_t scale, int16_t x,
                                            int16_t y) {
    futer_uint8_lut_state *lut;
    futer_font_hershey_glyph **glyfpp;
    futer_font_hershey *font;
    futer_primitives *ret;
    futer_polyline *plp;
    size_t polylinecount;
    int16_t xoff;

    lut    = (futer_uint8_lut_state *) futer_lut_manager(1, scale);

    glyfpp = futer_render_text_utf8_to_hershey(text);

    font   = futer_font_hershey_get();

    xoff   = 0;
    polylinecount = 0;

    for (int i = 0; i < text->len; i++)
        if (glyfpp[i])
            polylinecount += glyfpp[i]->npolylines;

    ret = futer_primitives_new(polylinecount);

    for (int i = 0; i < text->len; i++) {
        if (!glyfpp[i] || glyfpp[i] == futer_font_hershey_space) {
            xoff += LUT8(lut, HERSHEY_SPACE_WIDTH);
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

    return ret;
}
