#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"

futer_size *futer_render_text_hershey_get_extents(futer_string *text,
                                                  uint16_t scale) {
    futer_font_hershey_glyph **hstr;
    futer_size *ret;

    hstr = futer_render_text_utf8_to_hershey(text);

    calloc_and_check(ret, 1, sizeof(futer_size));

    ret->width  = 0;
    ret->height = 0;

    for (int i = 0; i < text->len; i++) {
        if (!hstr[i])
            continue;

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

    for (i = 0; i < text->len - 1; i++)
        ret[i] = font->glyphs[hina[i]];

    free(hina);
    return ret;
}

futer_polyline **futer_render_text_hershey(futer_string *text,
                                           xcb_gcontext_t *pen,
                                           uint16_t scale, int16_t x,
                                           int16_t y) {
    futer_font_hershey_glyph **hstr;
    futer_font_hershey *font;
    futer_polyline **target;
    int16_t xoff, polylinecount;
    int i, nth;

    hstr          = futer_render_text_utf8_to_hershey(text);

    font          = futer_font_hershey_get();

    nth           = 0;
    xoff          = 0;
    polylinecount = 0;

    for (i = 0; i < text->len; i++)
        if (hstr[i])
            polylinecount += hstr[i]->npolylines;

    polylinecount++;

    calloc_and_check(target, polylinecount + 1,
                     sizeof(futer_polyline *));

    for (i = 0; i < text->len; i++) {
        if (!hstr[i]) {
            xoff += 32;
            continue;
        }
        xoff -= hstr[i]->left;
        for (int j = 0; j < hstr[i]->npolylines; j++) {
            calloc_and_check(target[nth], 1, sizeof(futer_polyline));

            calloc_and_check(target[nth]->points,
                             hstr[i]->polylines[j]->npoints,
                             sizeof(futer_point *));
            target[nth]->pen = pen;

            for (int k = 0; k < hstr[i]->polylines[j]->npoints; k++) {
                int16_t lx, ly;

                lx = hstr[i]->polylines[j]->points[k]->x;
                ly = hstr[i]->polylines[j]->points[k]->y;
                target[nth]->points[k] =
                    futer_point_new(lx + x + xoff, ly + y);
                target[nth]->npoints++;
            }
            nth++;
        }
        xoff += hstr[i]->right;
    }

    target[nth] = NULL;

    return target;
}
