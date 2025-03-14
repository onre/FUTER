#include "futer.h"
#include "fucros.h"
#include "xcb.h"
#include "os.h"
#include "gfxbuf.h"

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

/* clear the area occupied by the sub on the surface's frontbuf
 * by painting a filled rectangle of correct size with surface's
 * background pen.
 */
void futer_surface_clear_sub_rect(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

#if 0
    if (!(rect = _subrect(subp)))
        return;

    xcb_poly_fill_rectangle(
        futer->screen->xcb_conn, surfacep->frontbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, surfacep)[1], 1, rect);


    free(rect);
#endif
    surfacep->front->v->clear_area(
        surfacep->front,
        subp->position->eff_x,
        subp->position->eff_y,
        subp->size->width,
        subp->size->height
    );
}

/* copy subdrawable s's either buf on surface p.
 * @param void *p the surface to copy on
 * @param void *s the subdrawable to copy
 *
 * the buffer from which the copying commences is indicated in the
 * subdrawable's drawinfo flags.
 */
void futer_surface_copy_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    surfacep->front->v->copy_area(
        surfacep->front,
        (subp->_drawinfo->flags & FUTER_DRAWINFO_USE_BACKBUF)
            ? subp->back
            : subp->front,
        0,
        0,
        subp->position->eff_x,
        subp->position->eff_y,
        subp->size->width,
        subp->size->height
    );

#if 0
    futer_copy_area(
        surfacep->front,
        (subp->_drawinfo->flags & FUTER_DRAWINFO_USE_BACKBUF)
            ? subp->back
            : subp->front,
        subp->position,
        futer->zero_position,
        subp->size,
        1,
        0
    );
#endif
}

void futer_surface_add_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    if (!surfacep->subs) {
        surfacep->asubs = FUTER_INITIAL_ANYTHING;
        calloc_and_check(
            surfacep->subs, surfacep->asubs, sizeof(futer_drawable_t *)
        );
    } else if (surfacep->nsubs == surfacep->asubs) {
        reallocarray_and_check(
            surfacep->subs,
            (surfacep->asubs += FUTER_INITIAL_ANYTHING),
            sizeof(futer_drawable_t *)
        );
    }

    surfacep->subs[surfacep->nsubs] = subp;
    surfacep->nsubs++;

    subp->surface = (futer_drawable_t *) surfacep;

    surfacep->state->draw |= FUTER_S_MUST_RELAYOUT;
}

/* go through the surface's subdrawables, copy the redrawn ones upwards,
 * clear the flag and redraw self if any were found.
 */
void futer_surface_update(void *p) {
    futer_surface_t *surfacep;
    int found = 0;

    _p_to_surfacep;

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->state->draw & FUTER_S_REDRAWN) {
            futer_surface_clear_sub_rect(surfacep, surfacep->subs[i]);
            futer_surface_copy_sub(surfacep, surfacep->subs[i]);
            found++;
            surfacep->subs[i]->state->draw &= ~FUTER_S_REDRAWN;
        }
    }

    if (found) surfacep->redraw(surfacep);
}

/**
 * re-layout all subs on the surface.
 */
void futer_surface_relayout(void *p) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    futer_layout_drawables_on_drawable(
        surfacep, surfacep->subs, surfacep->nsubs
    );
}

/* send a provocation to all subdrawables of surface p
 */
void futer_surface_provoke_recursively(void *p) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->state->draw
            & (FUTER_S_MUST_REDRAW | FUTER_S_MUST_RECALC
               | FUTER_S_MUST_UPDATE)) {
            if (surfacep->subs[i]->traits & FUTER_TRAIT_SURFACE) {
                futer_surface_provoke_recursively(surfacep->subs[i]);
            }
            futer_drawable_provoke(surfacep->subs[i]);
        }
    }
}
