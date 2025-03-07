#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"
#include "os.h"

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

void futer_colorpicker_mark_selected(futer_colorpicker *colorpickerp,
                                     int16_t x, int16_t y,
                                     uint16_t width, uint16_t height,
                                     int paletteindex) {
    futer_polyline *plp;
    uint8_t negindex;
    uint16_t corr, linewidth;

    corr      = D_EM16THS(colorpickerp, 0, 1);
    linewidth = D_EM16THS(colorpickerp, 0, 2);

    x         = x + corr;
    y         = y + corr;
    width     = width - (corr * 2);
    height    = height - (corr * 2);


    plp       = futer_polyline_new(5);

    futer_polyline_add_point(plp, x, y);
    futer_polyline_add_point(plp, x + width, y);
    futer_polyline_add_point(plp, x + width, y + height);
    futer_polyline_add_point(plp, x, y + height);
    futer_polyline_add_point(plp, x, y);

    if (paletteindex > 16 && paletteindex < 232) {
        negindex = ~paletteindex;
        plp->pen = &futer->screen->palette->pen(negindex, linewidth);
    } else if (paletteindex < 8
               || (paletteindex >= 232 && paletteindex < 240)) {
        plp->pen = &futer->screen->palette->pen(15, linewidth);
    } else {
        plp->pen = &futer->screen->palette->pen(0, linewidth);
    }

    futer_drawinfo_add_primitive(colorpickerp->_drawinfo,
                                 (futer_primitive *) plp);
}

int futer_colorpicker_find_index_by_rgb(uint32_t color) {
    for (int i = 0; i < FUTER_PALETTE_COLOURS; i++)
        if (futer->screen->palette->rgb[i] == color)
            return i;

    return 0;
}


void futer_colorpicker_recalc(void *p) {
    futer_colorpicker *colorpickerp;
    uint16_t xstep, ystep, x, y, selx, sely, selwidth, selheight,
        xcorr1, xcorrn, eff_xstep, xcorr;
    futer_polyfill *pfp;
    int paletteindex, selindex;

    _p_to_colorpickerp;

    colorpickerp->_drawinfo->size     = colorpickerp->size;
    colorpickerp->_drawinfo->position = colorpickerp->position;

    futer_primitives_clear(colorpickerp->_drawinfo->primitives);

    xstep = colorpickerp->size->width / 16;
    ystep = (colorpickerp->size->height - D_EM16THS(colorpickerp, 1, 0))
            / 14;

#if 0
    xcorr1       = (colorpickerp->size->width - (xstep * 16)) / 2;
    xcorrn       = colorpickerp->size->width - (xstep * 16) - xcorr1;
#endif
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
        } else
            eff_xstep = xstep;

        y   = 0;

        pfp = futer_polyfill_new(4);

        futer_polyfill_add_point(pfp, x, y);
        futer_polyfill_add_point(pfp, x + eff_xstep, y);
        futer_polyfill_add_point(pfp, x + eff_xstep, y + ystep);
        futer_polyfill_add_point(pfp, x, y + ystep);

        pfp->pen = &futer->screen->palette->pen(paletteindex, 1);
        futer_drawinfo_add_primitive(colorpickerp->_drawinfo,
                                     (futer_primitive *) pfp);

        if (futer->screen->palette->rgb[paletteindex]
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

            pfp->pen = &futer->screen->palette->pen(paletteindex, 1);

            futer_drawinfo_add_primitive(colorpickerp->_drawinfo,
                                         (futer_primitive *) pfp);

            if (futer->screen->palette->rgb[paletteindex]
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
        if (!(yi % 2))
            y = ystep + (6 + (yi / 2)) * ystep;
        else
            y = ystep + ystep + (yi / 2) * ystep;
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

        pfp->pen = &futer->screen->palette->pen(paletteindex, 1);

        futer_drawinfo_add_primitive(colorpickerp->_drawinfo,
                                     (futer_primitive *) pfp);

        if (futer->screen->palette->rgb[paletteindex]
            == colorpickerp->current_color) {
            selx      = x;
            sely      = y;
            selwidth  = xstep;
            selheight = ystep;
            selindex  = paletteindex;
        };
    }

    if (selindex != -1) {
        futer_colorpicker_mark_selected(colorpickerp, selx, sely,
                                        selwidth, selheight, selindex);

        futer_drawable_asprintf(colorpickerp, 0,
                                colorpickerp->size->height - 16, 0x30,
                                "Index %d", colorpickerp->index);
        futer_drawable_asprintf(
            colorpickerp, colorpickerp->size->width / 2,
            colorpickerp->size->height - 16, 0x30, "RGB 0x%06X",
            colorpickerp->current_color);
    } else {
        futer_drawable_asprintf(colorpickerp, 0,
                                colorpickerp->size->height - 16, 0x30,
                                "no selection");
    }

    colorpickerp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
    colorpickerp->state->draw |= FUTER_S_MUST_REDRAW;
}

void futer_colorpicker_click(void *p, futer_event *fep) {
    futer_colorpicker *colorpickerp;
    futer_pixel_t *pixel;
    futer_event *nfep;
    uint32_t new_color;
    int16_t x, y;

    _p_to_colorpickerp;

    if (fep->type == FUTER_E_BUTTON_PRESS) {
        x     = fep->position->x - colorpickerp->position->eff_x;
        y     = fep->position->y - colorpickerp->position->eff_y;

        pixel = futer_get_pixel_from_xcb_drawable(
            colorpickerp->xcb_drawable, FUTER_PIXEL_SOURCE_XCB_DRAWABLE,
            x, y);

        new_color = pixel->value & ~(0xff << 24);

#if 0
        dprintf(D_GANGSTA "today I am feeling #%02x%02x%02x\n",
                futer_pixel_r(pixel), futer_pixel_g(pixel),
                futer_pixel_b(pixel));
#endif
        if (colorpickerp->current_color == new_color)
            return;

        colorpickerp->current_color = new_color;
        colorpickerp->index =
            futer_colorpicker_find_index_by_rgb(new_color);

        colorpickerp->recalc(colorpickerp);

        nfep         = futer_event_new(FUTER_E_REFRESH_REQUEST);
        nfep->target = colorpickerp->surface;
        futer_event_add(nfep, p);
    }
}

futer_colorpicker *futer_colorpicker_create(futer_size_t *fszp,
                                            futer_position_t *fpp,
                                            uint32_t color) {
    futer_colorpicker *colorpickerp;

    calloc_and_check(colorpickerp, 1, sizeof(futer_colorpicker));

    ONE_OF_FUTYPE(colorpickerp, FUTYPE_COLORPICKER);

    colorpickerp->traits =
        FUTER_TRAIT_WANT_HITBOX | FUTER_TRAIT_WANT_FRAME;

    futer_drawable_init((futer_drawable_t *) colorpickerp,
                        futer_drawable_refresh,
                        futer_colorpicker_recalc, futer_drawable_draw);

    colorpickerp->eventmask =
        FUTER_E_REDRAW_REQUEST | FUTER_E_REFRESH_REQUEST
        | FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE;

    colorpickerp->current_color = color;
    colorpickerp->color         = color;
    colorpickerp->click         = futer_colorpicker_click;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        colorpickerp->set_size((futer_drawable_t *) colorpickerp, fszp);
    }

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        colorpickerp->set_position((futer_drawable_t *) colorpickerp,
                                   fpp);
    }

    return colorpickerp;
}
