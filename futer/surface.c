#include "futer.h"
#include "fucros.h"
#include "xcb.h"
#include "os.h"
#include "gfxbuf.h"

const static futer_surface_vtable_t _futer_surface_global_vtable = {
    .relayout            = futer_surface_relayout,
    .copy_sub            = futer_surface_copy_sub,
    .add_sub             = futer_surface_add_sub,
    .draw_sub            = NULL,
    .update              = futer_surface_update,
    .provoke_recursively = futer_surface_provoke_recursively,
    .recalc_recursively  = futer_surface_recalc_recursively,
};

void futer_surface_init(void *p) {
    futer_surface_t *surfacep;
    _p_to_surfacep;

    memcpy(
        &surfacep->s,
        &_futer_surface_global_vtable,
        sizeof(futer_surface_vtable_t)
    );
}

/* clear the area occupied by the sub on the surface's frontbuf
 * by painting a filled rectangle of correct size with surface's
 * background pen.
 */
void futer_surface_clear_sub_rect(void *p, void *s) {
#if 0
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    surfacep->front->v->clear_area(
        surfacep->front,
        subp->position->eff_x,
        subp->position->eff_y,
        subp->size->width,
        subp->size->height
    );
#endif
}

/* copy subdrawable s's either buf on surface p.
 * @param void *p the surface to copy on
 * @param void *s the subdrawable to copy
 *
 * the buffer from which the copying commences is indicated in the
 * subdrawable's drawinfo flags.
 */
futer_surface_t *futer_surface_copy_sub(void *p, void *s) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

#if 0    
    futer_drawable_t *subp;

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
#endif

    return surfacep;
}

futer_surface_t *futer_surface_add_sub(void *p, void *s) {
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

    return surfacep;
}

void futer_surface_resized(void *p, futer_event_t *fep) {
#if 0
    futer_surface_t *surfacep;

    _p_to_surfacep;
#endif
}

/* go through the surface's subdrawables, copy the redrawn ones upwards,
 * clear the flag and redraw self if any were found.
 */
futer_surface_t *futer_surface_update(void *p) {
    futer_surface_t *surfacep;
    int found = 0;

    _p_to_surfacep;

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->state->draw & FUTER_S_REDRAWN) {
            futer_surface_clear_sub_rect(surfacep, surfacep->subs[i]);
            surfacep->s.copy_sub(surfacep, surfacep->subs[i]);
            found++;
            surfacep->subs[i]->state->draw &= ~FUTER_S_REDRAWN;
        }
    }

    if (found) {
        /* surfacep->d.redraw(surfacep);*/
        surfacep->state->draw |= FUTER_S_MUST_REDRAW;
    }

    return surfacep;
}

/**
 * re-layout all subs on the surface.
 */
futer_surface_t *futer_surface_relayout(void *p) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    futer_layout_drawables_on_drawable(
        surfacep, surfacep->subs, surfacep->nsubs
    );

    return surfacep;
}

/* send a provocation to all subdrawables of surface p
 */
futer_surface_t *
futer_surface_provoke_recursively(void *p, void *origin) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->state->draw
            & (FUTER_S_MUST_REDRAW | FUTER_S_MUST_RECALC
               | FUTER_S_MUST_UPDATE)) {
            if (surfacep->subs[i]->traits & FUTER_TRAIT_SURFACE) {
                futer_surface_provoke_recursively(
                    surfacep->subs[i], origin
                );
            }
            futer_drawable_provoke(surfacep->subs[i], origin);
        }
    }

    return surfacep;
}

/* flag all subs for all operations and provoke.
 */
futer_surface_t *
futer_surface_recalc_recursively(void *p, void *origin) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    for (int i = 0; i < surfacep->nsubs; i++) {
        surfacep->subs[i]->state->draw |= FUTER_S_MUST_REDRAW
                                          | FUTER_S_MUST_RECALC
                                          | FUTER_S_MUST_UPDATE;
        if (surfacep->subs[i]->traits & FUTER_TRAIT_SURFACE) {
            surfacep->subs[i]->state->draw |= FUTER_S_MUST_RELAYOUT;
            futer_surface_recalc_recursively(surfacep->subs[i], origin);
        }
        futer_drawable_provoke(surfacep->subs[i], origin);
    }

    return surfacep;
}
