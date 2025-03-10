#include "futer.h"
#include "fucros.h"
#include "xcb.h"
#include "os.h"

static xcb_rectangle_t *_subrect(futer_drawable_t *subp) {
    xcb_rectangle_t *rect;

    FUCHECK_DRAWABLE(subp);

    if (!subp->size || !subp->position) {
        _wtf_drawable(subp, "missing size and/or position\n");
        return NULL;
    }

    calloc_and_check(rect, 1, sizeof(xcb_rectangle_t));

    rect->x      = subp->position->eff_x;
    rect->y      = subp->position->eff_y;
    rect->width  = subp->size->width;
    rect->height = subp->size->height;

    return rect;
}

void futer_surface_init(void *p) {
    futer_surface_t *surfacep;
    _p_to_surfacep;

    surfacep->add_sub  = futer_surface_add_sub;
    surfacep->copy_sub = futer_surface_copy_sub;
    surfacep->relayout = futer_surface_relayout;
}

/* clear the area occupied by the sub on the surface's backbuf
 * by painting a filled rectangle of correct size with surface's
 * background pen.
 */
void futer_surface_clear_sub_rect(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;
    xcb_rectangle_t *rect;

    _p_to_surfacep;
    _s_to_subp;

    if (!(rect = _subrect(subp)))
        return;

    xcb_poly_fill_rectangle(
        futer->screen->xcb_conn, surfacep->backbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, surfacep)[1], 1, rect);

    free(rect);
}

/* copy the sub's front to the surface's front or back depending on
 *  whether it claims to use the back buffer.
 */
void futer_surface_copy_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _p_to_subp;

    futer_copy_area(surfacep->frontbuf, subp->frontbuf, subp->position,
                    futer->zero_position, subp->size, 1, 0);
#if 0
    futer_copy_area(surfacep->frontbuf, surfacep->backbuf,
                    subp->position, subp->position, subp->size, 1, 1);
#endif
    surfacep->redraw(surfacep);
}

void futer_surface_add_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    if (!surfacep->subs) {
        surfacep->asubs = FUTER_INITIAL_ANYTHING;
        calloc_and_check(surfacep->subs, surfacep->asubs,
                         sizeof(futer_drawable_t *));
    } else if (surfacep->nsubs == surfacep->asubs) {
        reallocarray_and_check(
            surfacep->subs, (surfacep->asubs += FUTER_INITIAL_ANYTHING),
            sizeof(futer_drawable_t *));
    }

    surfacep->subs[surfacep->nsubs] = subp;
    surfacep->nsubs++;

    subp->surface = (futer_drawable_t *) surfacep;
}

/* copy the surface's back to the surface's front. this might, for example,
 * update the actual visible window.
 */
void futer_surface_update(void *p) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    if (surfacep->state->draw & FUTER_S_MUST_RECALC)
        surfacep->recalc(surfacep);
    if (surfacep->state->draw & FUTER_S_MUST_REDRAW)
        surfacep->redraw(surfacep);

    futer_drawable_back_to_front(surfacep);

    surfacep->state->draw &= ~FUTER_S_MUST_UPDATE;
}

void futer_surface_relayout(void *p) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    futer_layout_drawables_on_drawable(surfacep, surfacep->subs,
                                       surfacep->nsubs);
}
