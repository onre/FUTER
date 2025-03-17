#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"
#include "lut.h"
#include "event.h"

void futer_drawable_grid_calculate_grid(futer_drawable_grid_t *gridp) {
    uint32_t xlinestep, ylinestep, xcorr, ycorr, width, height,
        padwidth, padheight;
    futer_polysegment_t *psgp;

    C();

    if (gridp->grid_drawinfo->primitives)
        futer_primitives_clear(gridp->grid_drawinfo->primitives);

    /* xstep, ystep translate gridscale units to pixels */
    /* gridp->xstep = gridp->zoom ? gridp->zoom : 1; */

    gridp->xstep = 1;

    /*     gridp->xstep = (gridp->zoom / 8) ? (gridp->zoom / 8) : 1;*/
    gridp->ystep =
        gridp->xstep; /* for now ... separate h/v zoom coming */

    width  = gridp->xstep * gridp->grid_x_len;
    height = gridp->ystep * gridp->grid_y_len;


    if (width < gridp->size->width) padwidth = gridp->size->width;
    else padwidth = width;

    if (height < gridp->size->height) padheight = gridp->size->height;
    else padheight = height;

    if (gridp->grid_drawinfo->size) free(gridp->grid_drawinfo->size);
    if (gridp->overlay_drawinfo->size)
        free(gridp->overlay_drawinfo->size);

    gridp->grid_drawinfo->size    = futer_size_new(padwidth, padheight);
    gridp->overlay_drawinfo->size = futer_size_new(padwidth, padheight);

#if 0
    if (gridp->gridpads[gridp->zoom]) {
        gridp->gridpad = gridp->gridpads[gridp->zoom];
    } else {


    if (gridp->gridpad)
        futer_drawable_destroy_scratchpad(gridp->gridpad);

    if (gridp->drawpad)
        futer_drawable_destroy_scratchpad(gridp->drawpad);
    if (gridp->drawpadmask)
        futer_drawable_destroy_scratchpad(gridp->drawpadmask);

    gridp->gridpad = futer_drawable_create_scratchpad(
        gridp, padwidth, padheight, _root_bpp_t
    );
    gridp->drawpad = futer_drawable_create_scratchpad(
        gridp, padwidth, padheight, _root_bpp_t
    );

    gridp->drawpadmask =
	futer_drawable_create_mask(gridp, padwidth, padheight);
#endif

    psgp = futer_polysegment_new(
        gridp->grid_x_lines + gridp->grid_y_lines + 2
    );

    xlinestep =
        gridp->xstep * (gridp->grid_x_len / gridp->grid_x_lines);
    /* ylinestep = gridp->ystep * gridp->grid_y_lines; */
    ylinestep        = xlinestep;

    psgp->rgb        = gridp->grid_colour;
    psgp->line_width = 1;

    for (int xi = 0; xi <= gridp->grid_x_lines; xi++)
        futer_polysegment_add_segment(
            psgp,
            xlinestep * xi,
            0,
            xlinestep * xi,
            height * gridp->ystep
        );
    for (int yi = 0; yi <= gridp->grid_y_lines; yi++)
        futer_polysegment_add_segment(
            psgp,
            width * gridp->xstep,
            ylinestep * yi,
            0,
            ylinestep * yi
        );

    futer_drawinfo_add_primitive(
        gridp->grid_drawinfo, (futer_primitive *) psgp
    );

    /* basic grid drawn, whew */

    xcorr = (gridp->grid_x_lines % 2) ? 1 : 0;
    ycorr = (gridp->grid_y_lines % 2) ? 1 : 0;

    if (gridp->grid_options & FUTER_DRAWABLE_GRIDOPT_HILIT_AXIS) {

        psgp             = futer_polysegment_new(2);

        psgp->rgb        = gridp->highlight_colour;
        psgp->line_width = 1;

        futer_polysegment_add_segment(
            psgp,
            xlinestep * ((gridp->grid_x_lines / 2) + xcorr),
            0,
            xlinestep * ((gridp->grid_x_lines / 2) + xcorr),
            height
        );

        futer_polysegment_add_segment(
            psgp,
            0,
            ylinestep * ((gridp->grid_y_lines / 2) + ycorr),
            width,
            ylinestep * ((gridp->grid_y_lines / 2) + ycorr)
        );

        futer_drawinfo_add_primitive(
            gridp->grid_drawinfo, (futer_primitive *) psgp
        );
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
            } else break;
        }

        if (effxsubdivs || effysubdivs) {
            nit  = _ftems(0, 3, gridp->style);

            psgp = futer_polysegment_new(
                (gridp->subdivisions * gridp->grid_x_lines)
                + (gridp->subdivisions * gridp->grid_y_lines)
            );

            if (gridp->grid_options & FUTER_DRAWABLE_GRIDOPT_HILIT_AXIS)
                psgp->rgb = gridp->grid_subdiv_colour;
            else psgp->rgb = gridp->highlight_colour;
            psgp->line_width = 1;

            for (int si = 0; si < effxsubdivs; si++) {
                for (int xi = 0; xi < gridp->grid_x_lines; xi++) {
                    futer_polysegment_add_segment(
                        psgp,
                        xi * xlinestep + si * xsubstep,
                        ylinestep * (gridp->grid_y_lines / 2 + ycorr)
                            + nit,
                        xi * xlinestep + si * xsubstep,
                        ylinestep * (gridp->grid_y_lines / 2 + ycorr)
                            - nit
                    );
                }
            }
            for (int si = 0; si < effysubdivs; si++) {
                for (int yi = 0; yi < gridp->grid_y_lines; yi++) {
                    futer_polysegment_add_segment(
                        psgp,
                        xlinestep * (gridp->grid_x_lines / 2 + xcorr)
                            + nit,
                        yi * ylinestep + si * ysubstep,
                        xlinestep * (gridp->grid_x_lines / 2 + xcorr)
                            - nit,
                        yi * ylinestep + si * ysubstep
                    );
                }
            }

            futer_drawinfo_add_primitive(
                gridp->grid_drawinfo, (futer_primitive *) psgp
            );
        }
    }


#if 0
    futer_draw_drawinfo_on_xcb_drawable(gridp->grid_drawinfo,
                                        gridp->gridpad, 0, 0, 0, 0, 0);
        gridp->gridpads[gridp->zoom] = gridp->gridpad;
    }
#endif
}

static void futer_drawable_grid_draw_grid(futer_drawable_grid_t *gridp
) {
    futer_transmogrifier_chain_t *chainp;
    futer_drawinfo_t *dip;

    debugprintf(
        D_WTF "zoom %x initial_zoom %x\n",
        gridp->zoom,
        gridp->initial_zoom
    );

    if (gridp->zoom == gridp->initial_zoom)
        gridp->back->v->draw(gridp->back, gridp->grid_drawinfo, NULL);
    else {
        dip    = futer_drawinfo_copy(gridp->grid_drawinfo);

        chainp = futer_transmogrifier_chain_new(NULL);
        chainp->f->set_input(chainp, dip->primitives);
        chainp->MOGRIFY(scale, gridp->zoom, gridp->zoom)->DESTROY();

        gridp->back->v->draw(gridp->back, dip, NULL);
        /* todo: cache dip */
    }
}

static void
futer_drawable_grid_draw_overlay(futer_drawable_grid_t *gridp) {
#if 0
    futer_int16_lut_state *lut;

    /* TODO: use drawpad */
    if (gridp->overlay_drawinfo
        && gridp->overlay_drawinfo->primitives->nprimitives) {
        lut = (futer_int16_lut_state *) futer_lut_manager(
            2, FUTER_OTHER_SCALE * gridp->xstep, FUTER_LUT_LIN
        );

        futer_draw_drawinfo_on_xcb_drawable(
            gridp->overlay_drawinfo,
            gridp->gridpad,
            gridp->grid_x_len / 2 * gridp->xstep,
            gridp->grid_y_len / 2 * gridp->ystep,
            lut,
            lut,
            0
        );
    }
#endif
    gridp->back->v->draw(gridp->back, gridp->overlay_drawinfo, NULL);
}

void futer_drawable_grid_clear_overlay(futer_drawable_grid_t *gridp) {
    futer_primitives_clear(gridp->overlay_drawinfo->primitives);
}

void futer_drawable_grid_draw_on_overlay(
    futer_drawable_grid_t *gridp, futer_primitives_t *primp
) {
    futer_drawinfo_add_primitives(gridp->overlay_drawinfo, primp);
}

void futer_drawable_grid_recalc(void *p) {
    futer_drawable_grid_t *gridp;

    _p_to_gridp;

    debugprintf(D_WTF "recalculating...\n");

    gridp->_drawinfo->size     = gridp->size;
    gridp->_drawinfo->position = gridp->position;

    futer_primitives_clear(gridp->_drawinfo->primitives);

    /* detect size / zoom change and redraw gridpad if necessary */

    futer_drawable_grid_calculate_grid(gridp);
}

void futer_drawable_grid_redraw(void *p) {
    futer_copyarea_t *copyareap;
    futer_drawable_grid_t *gridp;

    _p_to_gridp;

    futer_drawable_grid_draw_grid(gridp);

    futer_drawable_grid_draw_overlay(gridp);

    futer_drawinfo_clear_primitives(gridp->_drawinfo);

    copyareap = futer_copyarea_new(
        0, 0, 0, 0, gridp->size->width, gridp->size->height, gridp->back
    );
    futer_drawinfo_add_primitive(gridp->_drawinfo, copyareap);

    gridp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

/**
 *
 * grid_x_len		length of grid x axis
 * grid_y_len		length of grid y axis
 * grid_x_lines		how many horiz lines to show
 * grid_y_lines		how many vert lines to show
 * subdivisions		subdivisions to show between the lines
 * grid_options		futer_drawable_grid_options_t
 * initial_zoom		dammit. no idea anymore.
 */

futer_drawable_grid_t *futer_drawable_grid_create(
    uint32_t grid_x_len, uint32_t grid_y_len, uint32_t x_lines,
    uint32_t y_lines, uint8_t subdivisions, uint32_t initial_zoom,
    futer_drawable_grid_options_t grid_options
) {
    futer_drawable_grid_t *gridp;

    calloc_and_check(gridp, 1, sizeof(futer_drawable_grid_t));

    ONE_OF_FUTYPE(gridp, FUTYPE_GRID);

    futer_drawable_init((futer_drawable_t *) gridp);

    gridp->d.recalc      = futer_drawable_grid_recalc;
    gridp->d.redraw      = futer_drawable_grid_redraw;

    gridp->grid_x_len    = grid_x_len;
    gridp->grid_y_len    = grid_y_len;

    gridp->grid_drawinfo = futer_drawinfo_new(FUTER_INITIAL_ANYTHING);
    gridp->overlay_drawinfo =
        futer_drawinfo_new(FUTER_INITIAL_ANYTHING);

    gridp->grid_x_lines = x_lines;
    gridp->grid_y_lines = y_lines;
    gridp->subdivisions = subdivisions;
    gridp->grid_options = grid_options;

    if (!initial_zoom) initial_zoom = FUTER_BASE_SCALE_FACTOR;

    gridp->zoom         = initial_zoom * 4;
    gridp->initial_zoom = initial_zoom;
    gridp->zoomstep     = 16;

    gridp->grid_colour  = futer_gimme_rgb(FUTER_COLPURP_FG, gridp);
    gridp->grid_subdiv_colour =
        futer_gimme_rgb(FUTER_COLPURP_FG, gridp);
    gridp->highlight_colour =
        futer_gimme_rgb(FUTER_COLPURP_EMPHASIS, gridp);

    gridp->zoom_plus       = futer_drawable_grid_zoom_plus;
    gridp->zoom_minus      = futer_drawable_grid_zoom_minus;
    gridp->zoom_initial    = futer_drawable_grid_zoom_initial;

    gridp->clear_overlay   = futer_drawable_grid_clear_overlay;
    gridp->draw_on_overlay = futer_drawable_grid_draw_on_overlay;

    gridp->eventmask = FUTER_E_REDRAW_REQUEST | FUTER_E_REFRESH_REQUEST
                       | FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE
                       | FUTER_E_KEYDOWN | FUTER_E_KEYUP;

    gridp->traits  = FUTER_TRAIT_WANT_HITBOX | FUTER_TRAIT_WANT_BACKBUF;

    gridp->d.click = futer_drawable_grid_click;
#if 0
    gridp->d.keydown = futer_drawable_grid_keydown;
#endif

    gridp->grid_x = 0;
    gridp->grid_y = 0;

    return gridp;
}

void futer_drawable_grid_zoom_plus(void *p) {
    futer_drawable_grid_t *gridp;

    _p_to_gridp;

    C();

    if (gridp->zoom + gridp->zoomstep < 0) return;
    gridp->zoom += gridp->zoomstep;
    gridp->state->draw |= FUTER_S_MUST_REDRAW;
    gridp->d.provoke(gridp, gridp);
}

void futer_drawable_grid_zoom_minus(void *p) {
    futer_drawable_grid_t *gridp;

    _p_to_gridp;

    C();

    if (gridp->zoom - gridp->zoomstep < 0) return;
    gridp->zoom -= gridp->zoomstep;
    gridp->state->draw |= FUTER_S_MUST_REDRAW;
    gridp->d.provoke(gridp, gridp);
}

void futer_drawable_grid_zoom_initial(void *p) {
    futer_drawable_grid_t *gridp;

    _p_to_gridp;

    gridp->zoom = gridp->initial_zoom;
    gridp->state->draw |= FUTER_S_MUST_REDRAW;
    gridp->d.provoke(gridp, gridp);
}

void futer_drawable_grid_keydown(void *p, futer_event_t *fep) {
    futer_drawable_grid_t *gridp;

    gridp = (futer_drawable_grid_t *) p;

#ifdef FUTER_DEBUG_KEYCODES
    debugprintf(D_GANGSTA "yo, %d\n", fep->code);
#endif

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
        gridp->zoom -= gridp->zoomstep;
        break;
    case 117:
        gridp->zoom += gridp->zoomstep;
        break;
    case 19:
        gridp->zoom = gridp->initial_zoom;
        break;
    default:
        return;
    }
}

void futer_drawable_grid_click(void *p, futer_event_t *fep) {
    futer_drawable_grid_t *gridp;
    int16_t origin_x, origin_y;
    futer_position_t *positionp;

    gridp = (futer_drawable_grid_t *) p;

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
        gridp->zoom += gridp->zoomstep;
        gridp->grid_x +=
            (fep->position->x - origin_x) / gridp->xstep / 2;
        gridp->grid_y +=
            (fep->position->y - origin_y) / gridp->ystep / 2;
        break;
    case 5:
        gridp->zoom -= gridp->zoomstep;
        break;
    case 6:
        gridp->grid_x -= (gridp->size->width / gridp->xstep) / 8;
        break;
    case 7:
        gridp->grid_x += (gridp->size->width / gridp->xstep) / 8;
        break;
    case 8:
    case 9:
        debugprintf(D_MISC "button %d\n", fep->code);
        break;
    default:
        return;
    };

    debugprintf(
        D_WTF "futer_drawable_grid_click(): zoom %d x %d\n",
        gridp->zoom,
        gridp->grid_x
    );

    /* 4 5 rulla, 6 7 sivut, 8 9 back forward */
}
