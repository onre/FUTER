#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"
#include "os.h"
#include "gfxbuf.h"

#include "event.h"

#define PROWS  12
#define PCOLS  18
#define PXSTEP 20
#define PYSTEP 20

/**
 * this thing effectively draws itself as a 12x18 but has an extra row at
 * both top and bottom so aspect ratio is more like 7:9
 *
 * how should it lay itself out? it needs to be able to produce a line
 * of text below the picker itself to let the user know what is picked.
 *
 * 
 *
 */

void futer_colorpicker_mark_selected(
    futer_colorpicker *colorpickerp, int16_t x, int16_t y,
    uint16_t width, uint16_t height, int paletteindex
) {
    futer_polyline_t *plp;
    uint8_t negindex;
    uint16_t corr;

    corr   = D_EM16THS(colorpickerp, 0, 1);

    x      = x + corr;
    y      = y + corr;
    width  = width - (corr * 2);
    height = height - (corr * 2);

    plp    = futer_polyline_new(5);

    futer_polyline_add_point(plp, x, y);
    futer_polyline_add_point(plp, x + width, y);
    futer_polyline_add_point(plp, x + width, y + height);
    futer_polyline_add_point(plp, x, y + height);
    futer_polyline_add_point(plp, x, y);

    if (paletteindex > 16 && paletteindex < 232) {
        negindex = ~paletteindex;
        plp->rgb = futer_gimme_palette_rgb(negindex);
    } else if (paletteindex < 8
               || (paletteindex >= 232 && paletteindex < 240)) {
        plp->rgb = futer_gimme_palette_rgb(15);
    } else {
        plp->rgb = futer_gimme_palette_rgb(0);
    }

    plp->line_width = D_EM16THS(colorpickerp, 0, 2);

    futer_drawinfo_add_primitive(
        colorpickerp->_drawinfo, (futer_primitive *) plp
    );
}

int futer_colorpicker_find_index_by_rgb(uint32_t color) {
    for (int i = 0; i < FUTER_PALETTE_COLOURS; i++)
        if (futer->screen->palette->entries[i]->rgb == color) return i;

    return 0;
}


void futer_colorpicker_recalc(void *p) {
    futer_colorpicker *colorpickerp;
    uint16_t xstep, ystep, x, y, selx, sely, selwidth, selheight,
        eff_xstep, xcorr;
    futer_polyfill_t *pfp;
    int paletteindex, selindex;

    _p_to_colorpickerp;

    colorpickerp->_drawinfo->size     = colorpickerp->size;
    colorpickerp->_drawinfo->position = colorpickerp->position;

    futer_primitives_clear(colorpickerp->_drawinfo->primitives);

    xstep = colorpickerp->size->width / 16;
    ystep = (colorpickerp->size->height - D_EM16THS(colorpickerp, 1, 0))
            / 14;

    xcorr        = colorpickerp->size->width - (xstep * 16);

    paletteindex = 0;

    selx = sely = 0;
    selindex    = -1;

    x           = 0;
    y           = 0;

    for (int i = 0; i < 16; i++) {
        if (xcorr && i % 2) {
            eff_xstep = xstep + 1;
            xcorr--;
        } else eff_xstep = xstep;

        y   = 0;

        pfp = futer_polyfill_new(4);

        futer_polyfill_add_point(pfp, x, y);
        futer_polyfill_add_point(pfp, x + eff_xstep, y);
        futer_polyfill_add_point(pfp, x + eff_xstep, y + ystep);
        futer_polyfill_add_point(pfp, x, y + ystep);

        pfp->rgb = futer_gimme_palette_rgb(paletteindex);
        futer_drawinfo_add_primitive(
            colorpickerp->_drawinfo, (futer_primitive *) pfp
        );

        if (futer->screen->palette->entries[paletteindex]->rgb
            == colorpickerp->current_color) {
            selx      = x;
            sely      = y;
            selwidth  = eff_xstep;
            selheight = ystep;
            selindex  = paletteindex;
        }
        paletteindex++;
        x += eff_xstep;
    }

    x     = 0;
    y     = ystep;
    xstep = colorpickerp->size->width / 18;

    for (int yi = 0; yi < PROWS; yi++) {
        for (int xi = 0; xi < PCOLS; xi++) {
            pfp = futer_polyfill_new(4);

            futer_polyfill_add_point(pfp, x, y);
            futer_polyfill_add_point(pfp, x + xstep, y);
            futer_polyfill_add_point(pfp, x + xstep, y + ystep);
            futer_polyfill_add_point(pfp, x, y + ystep);

            pfp->rgb = futer_gimme_palette_rgb(paletteindex);

            futer_drawinfo_add_primitive(
                colorpickerp->_drawinfo, (futer_primitive *) pfp
            );

            if (futer->screen->palette->entries[paletteindex]->rgb
                == colorpickerp->current_color) {
                selx      = x;
                sely      = y;
                selwidth  = xstep;
                selheight = ystep;
                selindex  = paletteindex;
            };

            paletteindex++;

            x += xstep;
        }
        if (!(yi % 2)) y = ystep + (6 + (yi / 2)) * ystep;
        else y = ystep + ystep + (yi / 2) * ystep;
        x = 0;
    }

    xstep = colorpickerp->size->width / 24;

    for (int i = 0; i < 24; i++) {
        x            = i * xstep;
        y            = ystep * (PROWS + 1);

        paletteindex = 232 + i;

        pfp          = futer_polyfill_new(4);

        futer_polyfill_add_point(pfp, x, y);
        futer_polyfill_add_point(pfp, x + xstep, y);
        futer_polyfill_add_point(pfp, x + xstep, y + ystep);
        futer_polyfill_add_point(pfp, x, y + ystep);

        pfp->rgb = futer_gimme_palette_rgb(paletteindex);

        futer_drawinfo_add_primitive(
            colorpickerp->_drawinfo, (futer_primitive *) pfp
        );

        if (futer->screen->palette->entries[paletteindex]->rgb
            == colorpickerp->current_color) {
            selx      = x;
            sely      = y;
            selwidth  = xstep;
            selheight = ystep;
            selindex  = paletteindex;
        };
    }

    if (selindex != -1) {
        futer_colorpicker_mark_selected(
            colorpickerp, selx, sely, selwidth, selheight, selindex
        );

        futer_drawable_asprintf(
            colorpickerp,
            0,
            colorpickerp->size->height - 16,
            _fraction(3, 4, colorpickerp->scale),
            "Index %d",
            colorpickerp->index
        );
        futer_drawable_asprintf(
            colorpickerp,
            colorpickerp->size->width / 2,
            colorpickerp->size->height - 16,
            _fraction(3, 4, colorpickerp->scale),
            "RGB 0x%06X",
            colorpickerp->current_color
        );
    } else {
        futer_drawable_asprintf(
            colorpickerp,
            0,
            colorpickerp->size->height - 16,
            _fraction(3, 4, colorpickerp->scale),
            "no selection"
        );
    }
}

void futer_colorpicker_click(void *p, futer_event_t *fep) {
    futer_colorpicker *colorpickerp;
    int32_t x, y, ystep;

    _p_to_colorpickerp;

    if (fep->type == FUTER_E_BUTTON_PRESS) {
        x = fep->position->x - colorpickerp->position->eff_x;
        y = fep->position->y - colorpickerp->position->eff_y;

        debugprintf(D_WTF "colorpicker click: x %d y %d\n\n", x, y);

        if (x < 0 || y < 0) return;

        /* 14 rows, 18 columns except row 0 has 16 and row 13 has 24 */
        ystep =
            (colorpickerp->size->height - D_EM16THS(colorpickerp, 1, 0))
            / 14;

        if (x > colorpickerp->size->width || y > ystep * 14) return;

        if (y < ystep)
            colorpickerp->index =
                16 * x / colorpickerp->size->width; /* top row */
        else if (y > ystep * 13)
            colorpickerp->index =
                232
                + (24 * x / colorpickerp->size->width); /* bottom row */
        else
            colorpickerp->index = 16 + (18 * ((y - 1) / ystep))
                                  + (18 * x / colorpickerp->size->width
                                  ); /* all in-between rows */

        colorpickerp->current_color =
            futer_gimme_palette_rgb(colorpickerp->index);

        colorpickerp->state->draw |= FUTER_S_MUST_RECALC;
    }
}

futer_colorpicker *futer_colorpicker_create(uint32_t color) {
    futer_colorpicker *colorpickerp;

    calloc_and_check(colorpickerp, 1, sizeof(futer_colorpicker));

    ONE_OF_FUTYPE(colorpickerp, FUTYPE_COLORPICKER);

    colorpickerp->traits =
        FUTER_TRAIT_WANT_HITBOX | FUTER_TRAIT_WANT_FRAME;

    futer_drawable_init(colorpickerp);

    colorpickerp->d.recalc = futer_colorpicker_recalc;
    colorpickerp->d.click  = futer_colorpicker_click;

    colorpickerp->eventmask =
        FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE;

    colorpickerp->current_color = color;
    colorpickerp->color         = color;

    return colorpickerp;
}
