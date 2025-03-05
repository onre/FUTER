#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"
#include "lut.h"
#include "event.h"

void futer_grid_draw_grid_to_gridpad(futer_grid *gridp) {
    uint32_t xlinestep, ylinestep, xcorr, ycorr, width, height;
    futer_polysegment *psgp;
    futer_int16_lut_state *lut;

    C();

    futer_primitives_clear(gridp->grid_drawinfo->primitives);

    /* xstep, ystep translate gridscale units to pixels */

    gridp->xstep =
        gridp->size->width
        / (gridp->grid_x_len / gridp->zoom ? gridp->zoom : 1);
    gridp->ystep =
        gridp->xstep; /* for now ... separate h/v zoom coming */

    width  = gridp->xstep * gridp->grid_x_len;
    height = gridp->ystep * gridp->grid_y_len;

    if (gridp->gridpad)
        futer_drawable_destroy_scratchpad(gridp->gridpad);
    if (gridp->drawpad)
        futer_drawable_destroy_scratchpad(gridp->drawpad);

    gridp->gridpad =
        futer_drawable_create_scratchpad(gridp, width, height);
#if 0
    gridp->drawpad =
        futer_drawable_create_scratchpad(gridp, width, height);
#endif

    if (gridp->grid_drawinfo->size)
        free(gridp->grid_drawinfo->size);
    if (gridp->drawpad_drawinfo->size)
        free(gridp->drawpad_drawinfo->size);

    gridp->grid_drawinfo->size    = futer_size_new(width, height);
    gridp->drawpad_drawinfo->size = futer_size_new(width, height);

    psgp = futer_polysegment_new(gridp->grid_x_lines
                                 + gridp->grid_y_lines + 2);

    xlinestep =
        gridp->xstep * (gridp->grid_x_len / gridp->grid_x_lines);
    /* ylinestep = gridp->ystep * gridp->grid_y_lines; */
    ylinestep = xlinestep;

    psgp->pen = gridp->gridpen;

    for (int xi = 0; xi <= gridp->grid_x_lines; xi++)
        futer_polysegment_add_new_segment(
            psgp, xlinestep * xi, 0, xlinestep * xi,
            gridp->size->height * gridp->ystep);
    for (int yi = 0; yi <= gridp->grid_y_lines; yi++)
        futer_polysegment_add_new_segment(
            psgp, gridp->size->width * gridp->xstep, ylinestep * yi, 0,
            ylinestep * yi);

    futer_drawinfo_add_primitive(gridp->grid_drawinfo,
                                 (futer_primitive *) psgp);

    /* basic grid drawn, whew */

    xcorr = (gridp->grid_x_lines % 2) ? 1 : 0;
    ycorr = (gridp->grid_y_lines % 2) ? 1 : 0;

    if (gridp->grid_options & FUTER_GRIDOPT_HILIT_AXIS) {

        psgp      = futer_polysegment_new(2);

        psgp->pen = gridp->highlightpen;

        futer_polysegment_add_new_segment(
            psgp, xlinestep * ((gridp->grid_x_lines / 2) + xcorr), 0,
            xlinestep * ((gridp->grid_x_lines / 2) + xcorr), height);

        futer_polysegment_add_new_segment(
            psgp, 0, ylinestep * ((gridp->grid_y_lines / 2) + ycorr),
            width, ylinestep * ((gridp->grid_y_lines / 2) + ycorr));

        futer_drawinfo_add_primitive(gridp->grid_drawinfo,
                                     (futer_primitive *) psgp);
    }

    if (gridp->subdivisions) {
        uint16_t nit, xsubstep, ysubstep, effxsubdivs, effysubdivs;

        effxsubdivs = gridp->subdivisions;
        effysubdivs = gridp->subdivisions;

        xsubstep    = 0;
        ysubstep    = 0;

        while (1) {
            xsubstep = xlinestep / effxsubdivs;
            ysubstep = ylinestep / effysubdivs;

            if (effxsubdivs > 1 && xsubstep < 10) {
                effxsubdivs /= 2;
            } else if (effysubdivs > 1 && ysubstep < 10) {
                effysubdivs /= 2;
            } else
                break;
        }

        if (effxsubdivs || effysubdivs) {
            nit  = _ftems(0, 3, gridp->style);

            psgp = futer_polysegment_new(
                (gridp->subdivisions * gridp->grid_x_lines)
                + (gridp->subdivisions * gridp->grid_y_lines));

            if (gridp->grid_options & FUTER_GRIDOPT_HILIT_AXIS)
                psgp->pen = gridp->subdivpen;
            else
                psgp->pen = gridp->gridpen;

            for (int si = 0; si < effxsubdivs; si++) {
                for (int xi = 0; xi < gridp->grid_x_lines; xi++) {
                    futer_polysegment_add_new_segment(
                        psgp, xi * xlinestep + si * xsubstep,
                        ylinestep * (gridp->grid_y_lines / 2 + ycorr)
                            + nit,
                        xi * xlinestep + si * xsubstep,
                        ylinestep * (gridp->grid_y_lines / 2 + ycorr)
                            - nit);
                }
            }
            for (int si = 0; si < effysubdivs; si++) {
                for (int yi = 0; yi < gridp->grid_y_lines; yi++) {
                    futer_polysegment_add_new_segment(
                        psgp,
                        xlinestep * (gridp->grid_x_lines / 2 + xcorr)
                            + nit,
                        yi * ylinestep + si * ysubstep,
                        xlinestep * (gridp->grid_x_lines / 2 + xcorr)
                            - nit,
                        yi * ylinestep + si * ysubstep);
                }
            }

            futer_drawinfo_add_primitive(gridp->grid_drawinfo,
                                         (futer_primitive *) psgp);
        }
    }



    futer_draw_drawinfo_on_xcb_drawable(gridp->grid_drawinfo,
                                        gridp->gridpad, 0, 0, 0, 0);
    /* TODO: use drawpad */
    if (gridp->drawpad_drawinfo
        && gridp->drawpad_drawinfo->primitives->nprimitives) {
        lut = (futer_int16_lut_state *) futer_lut_manager(
            2, FUTER_OTHER_SCALE * gridp->xstep, FUTER_LUT_LIN);

        futer_draw_drawinfo_on_xcb_drawable(
            gridp->drawpad_drawinfo, gridp->gridpad,
            gridp->grid_x_len / 2 * gridp->xstep,
            gridp->grid_y_len / 2 * gridp->ystep, lut, lut);
    }
}

void futer_grid_clear(futer_grid *gridp) {
    futer_primitives_clear(gridp->drawpad_drawinfo->primitives);
}

void futer_grid_draw_on_grid(futer_grid *gridp,
                             futer_primitives *primp) {
    futer_drawinfo_add_primitives(gridp->drawpad_drawinfo, primp);
}

static futer_position_t *
futer_grid_gridpad_position(futer_grid *gridp) {
    futer_position_t *positionp;

    positionp = futer_position_new(
        gridp->grid_drawinfo->size->width / 2
            + (gridp->xstep * gridp->grid_x) - (gridp->size->width / 2),
        gridp->grid_drawinfo->size->height / 2
            + (gridp->ystep * gridp->grid_y)
            - (gridp->size->height / 2));

    return positionp;
}

void futer_grid_recalc(void *p) {
    futer_copyarea *copyareap;
    futer_position_t *gridpos;
    futer_grid *gridp;

    _p_to_gridp;

    gridp->_drawinfo->size     = gridp->size;
    gridp->_drawinfo->position = gridp->position;

    futer_primitives_clear(gridp->_drawinfo->primitives);

    /* detect size / zoom change and redraw gridpad if necessary */

    futer_grid_draw_grid_to_gridpad(gridp);

    gridpos = futer_grid_gridpad_position(gridp);

    futer_copy_area(gridp->_drawinfo->xcb_drawable, gridp->gridpad,
                    futer->zero_position, gridpos, gridp->size,
                    USE_ABS_XY, USE_ABS_XY);

    copyareap = futer_copyarea_new(0, 0);
    futer_drawinfo_add_primitive(gridp->_drawinfo, copyareap);

    gridp->_drawinfo->flags = FUTER_DRAWINFO_CLEAR;

    gridp->state->draw |= FUTER_S_NEED_REDRAW;
}

/**
 *
 * grid_x_len		length of grid x axis
 * grid_y_len		length of grid y axis
 * grid_x_lines		how many horiz lines to show
 * grid_y_lines		how many vert lines to show
 * subdivisions		subdivisions to show between the lines
 * grid_options		futer_grid_options_t
 * initial_zoom		if x = 10, initial_zoom 10 means all of x is shown
 */

futer_grid *futer_grid_create(uint32_t grid_x_len, uint32_t grid_y_len,
                              uint32_t x_lines, uint32_t y_lines,
                              uint8_t subdivisions,
                              uint32_t initial_zoom,
                              futer_grid_options grid_options) {
    futer_grid *gridp;

    calloc_and_check(gridp, 1, sizeof(futer_grid));

    ONE_OF_FUTYPE(gridp, FUTYPE_GRID);

    futer_drawable_init((futer_drawable *) gridp,
                        futer_drawable_refresh, futer_grid_recalc,
                        futer_drawable_draw);

    gridp->grid_x_len    = grid_x_len;
    gridp->grid_y_len    = grid_y_len;

    gridp->grid_drawinfo = futer_drawinfo_new(FUTER_INITIAL_ANYTHING);
    gridp->drawpad_drawinfo =
        futer_drawinfo_new(FUTER_INITIAL_ANYTHING);

    gridp->grid_x_lines = x_lines;
    gridp->grid_y_lines = y_lines;
    gridp->subdivisions = subdivisions;
    gridp->grid_options = grid_options;
    gridp->zoom         = initial_zoom;

    gridp->eventmask = FUTER_E_REDRAW_REQUEST | FUTER_E_REFRESH_REQUEST
                       | FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE
                       | FUTER_E_KEYDOWN | FUTER_E_KEYUP;

    gridp->traits        = FUTER_TRAIT_WANT_HITBOX;

    gridp->click         = futer_grid_click;
    gridp->keydown       = futer_grid_keydown;
    gridp->process_event = futer_drawable_process_event;

    gridp->grid_x        = 0;
    gridp->grid_y        = 0;

    gridp->gridpen       = &futer_gimme_pen(FUTER_COLPURP_FG, NULL)[1];
    gridp->subdivpen =
        &futer_gimme_pen(FUTER_COLPURP_EMPHASIS, NULL)[1];
    gridp->highlightpen =
        &futer_gimme_pen(FUTER_COLPURP_EMPHASIS, NULL)[1];
    return gridp;
}

void futer_grid_keydown(void *p, futer_event *fep) {
    futer_grid *gridp;

    gridp = (futer_grid *) p;

    dprintf(D_GANGSTA "yo, %d\n", fep->code);

    switch (fep->code) {
    case 142:
        gridp->grid_x = 0;
        gridp->grid_y = 0;
        break;
    case 111:
        gridp->grid_y -= (gridp->size->height / gridp->ystep) / 8;
        break;
    case 116:
        gridp->grid_y += (gridp->size->height / gridp->ystep) / 8;
        break;
    case 113:
        gridp->grid_x -= (gridp->size->width / gridp->xstep) / 8;
        break;
    case 114:
        gridp->grid_x += (gridp->size->width / gridp->xstep) / 8;
        break;
    case 112:
        gridp->zoom -= gridp->zoom / 8;
        break;
    case 117:
        gridp->zoom += gridp->zoom / 8;
        break;
    default:
        return;
    }

    gridp->state->draw |= FUTER_S_NEED_RECALC;

    futer_drawable_request_refresh(futer_find_window(gridp));
}

void futer_grid_click(void *p, futer_event *fep) {
    futer_grid *gridp;
    int16_t origin_x, origin_y;
    futer_position_t *positionp;

    gridp = (futer_grid *) p;

    positionp =
        futer_position_relative_to(gridp, futer_find_window(gridp));

    origin_x = positionp->eff_x + (gridp->size->width / 2);
    origin_y = positionp->eff_y + (gridp->size->height / 2);
    /**
     * origin:
     *
     *  gridp->position->eff_x + (gridp->size->width / gridp->xstep / 2)
     *
     */
    switch (fep->code) {
    case 1:
        gridp->grid_x += (fep->position->x - origin_x) / gridp->xstep;
        gridp->grid_y += (fep->position->y - origin_y) / gridp->ystep;
        break;
    case 4:
        gridp->zoom -= gridp->zoom / 8;
        gridp->grid_x +=
            (fep->position->x - origin_x) / gridp->xstep / 2;
        gridp->grid_y +=
            (fep->position->y - origin_y) / gridp->ystep / 2;
        break;
    case 5:
        gridp->zoom += gridp->zoom / 8;
        break;
    case 6:
        gridp->grid_x -= (gridp->size->width / gridp->xstep) / 8;
        break;
    case 7:
        gridp->grid_x += (gridp->size->width / gridp->xstep) / 8;
        break;
    case 8:
    case 9:
        dprintf(D_MISC "button %d\n", fep->code);
        break;
    default:
        return;
    };

    gridp->state->draw |= FUTER_S_NEED_RECALC;

    futer_drawable_request_refresh(futer_find_window(gridp));

    dprintf(D_WTF "zoom %d x %d\n", gridp->zoom, gridp->grid_x);

    /* 4 5 rulla, 6 7 sivut, 8 9 back forward */
}
