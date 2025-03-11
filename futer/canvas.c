#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "event.h"
#include "drawinfo.h"
#include "xcb.h"

void futer_canvas_recalc(void *p) {
    futer_canvas *canvasp;
    futer_window *fwp;
    futer_event *fep;

    _p_to_canvasp;

#if 0
    if (!canvasp->canvas_drawable)


        if (canvasp->state->draw & FUTER_S_MUST_RELAYOUT) {
            futer_layout_drawables_on_drawable(
                canvasp, canvasp->children, canvasp->nchildren);

            fwp = futer_find_window(canvasp);

            for (int i = 0; i < canvasp->nchildren; i++) {
                canvasp->children[i]->state->draw = FUTER_S_MUST_RECALC;

                fep         = futer_event_new(FUTER_E_REFRESH_REQUEST);
                fep->target = p;
                futer_event_add(fep, futer);

                if (fwp
                    && canvasp->children[i]->traits
                           & FUTER_TRAIT_WANT_HITBOX)
                    futer_window_update_hitbox(fwp,
                                               canvasp->children[i]);
            }
        }

    for (int i = 0; i < canvasp->nchildren; i++) {
        fwp = futer_find_window(canvasp);

        if (fwp
            && canvasp->children[i]->traits & FUTER_TRAIT_WANT_HITBOX)
            futer_window_update_hitbox(fwp, canvasp->children[i]);
    }

    futer_clear_xcb_drawable_by_size(
        canvasp->size, canvasp->frontbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, canvasp)[1]);
#endif
    futer_drawinfo_clear_primitives(canvasp->_drawinfo);

    futer_drawable_asprintf(canvasp, 512, 512, FUTER_BASE_SCALE,
                            FUTER_IPSUM);
}

void futer_canvas_draw(void *p) {
    futer_canvas *canvasp;

    _p_to_canvasp;

#if 0 
    futer_clear_xcb_drawable_by_size(
        canvasp->size, canvasp->backbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, canvasp)[1]);

    for (int i = 0; i < canvasp->nchildren; i++) {
        canvasp->children[i]->redraw(canvasp->children[i]);
        futer_copy_area(
            canvasp->frontbuf, canvasp->children[i]->frontbuf,
            canvasp->children[i]->position, futer->zero_position,
            canvasp->children[i]->size, 1, 0);
    }
#endif

    /* futer_drawable_draw(p); */
}

futer_canvas *futer_canvas_create(futer_size_t *fszp,
                                  futer_position_t *fpp) {
    futer_canvas *canvasp;

    calloc_and_check(canvasp, 1, sizeof(futer_canvas));

    ONE_OF_FUTYPE(canvasp, FUTYPE_CANVAS);

    calloc_and_check(canvasp->children, FUTER_INITIAL_ANYTHING,
                     sizeof(futer_drawable_t *));
    canvasp->achildren = FUTER_INITIAL_ANYTHING;

    futer_drawable_init(canvasp, futer_drawable_refresh,
                        futer_canvas_recalc, futer_canvas_draw);

    canvasp->set_size(canvasp, fszp);
    canvasp->set_position(canvasp, fpp);

    canvasp->traits =
        FUTER_TRAIT_WANT_FRAME; /*  | FUTER_TRAIT_SURFACE */

    canvasp->set_canvas_size = futer_canvas_set_canvas_size;

    /* canvasp->state->draw |= FUTER_S_MUST_RELAYOUT;*/

    return canvasp;
}

void futer_canvas_add_child(futer_canvas *canvasp, void *p) {
    futer_drawable_t *fdp;

    FUCHECK(canvasp, FUTYPE_CANVAS);

    _p_to_fdp;

    if (canvasp->achildren == canvasp->nchildren)
        reallocarray_and_check(canvasp->children,
                               (canvasp->achildren *= 2),
                               sizeof(futer_drawable_t *));

    futer_drawable_check(fdp);

    canvasp->children[canvasp->nchildren] = fdp;
    fdp->surface = (futer_drawable_t *) canvasp;

    fdp->set_style(fdp, canvasp->style);

    canvasp->nchildren++;
}

void futer_canvas_set_canvas_size(futer_canvas *canvasp,
                                  futer_size_t *fszp) {
    FUCHECK(canvasp, FUTYPE_CANVAS);
    FUCHECK(fszp, FUTYPE_SIZE);

    canvasp->canvas_size = fszp;
}
