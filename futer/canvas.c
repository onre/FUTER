#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "event.h"
#include "drawinfo.h"
#include "xcb.h"
#include "gfxbuf.h"

futer_surface_t *futer_canvas_relayout(void *p) {
    futer_surface_t *surfacep;
    futer_canvas *canvasp;

    _p_to_canvasp;
    _p_to_surfacep;

    futer_layout_drawables(
        canvasp->subs,
        canvasp->nsubs,
        canvasp->canvas_size->width,
        canvasp->canvas_size->height
    );

    return surfacep;
}

void futer_canvas_recalc(void *p) {
    futer_position_t *positionp;
    futer_surface_t *surfacep;
    futer_canvas *canvasp;

    _p_to_canvasp;
    _p_to_surfacep;

    if (!canvasp->canvas_size)
        canvasp->set_canvas_size(canvasp, canvasp->size);

    positionp =
        futer_position_relative_to(canvasp, futer_find_window(canvasp));

    canvasp->origin_x = positionp->eff_x + (canvasp->size->width / 2);
    canvasp->origin_y = positionp->eff_y + (canvasp->size->height / 2);

    canvasp->canvasbuf->v->clear(canvasp->canvasbuf);

    futer_drawinfo_clear_primitives(canvasp->_drawinfo);

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_HITBOX)
            futer_window_update_hitbox(
                futer_find_window(canvasp), surfacep->subs[i]
            );
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_FRAME)
            futer_drawable_add_frame(p, surfacep->subs[i]);
    }

    futer_draw_on_gfxbuf(
        surfacep->subs, surfacep->nsubs, canvasp->canvasbuf
    );
}

void futer_canvas_draw(void *p) {
#if 0
    futer_canvas *canvasp;

    _p_to_canvasp;

    canvasp->front->v->clear(canvasp->front)
        ->v
        ->copy_area(
            canvasp->front,
            canvasp->canvasbuf,
            canvasp->canvas_x,
            canvasp->canvas_y,
            0,
            0,
            canvasp->size->width,
            canvasp->size->height
        )
        ->v->draw(canvasp->front, canvasp->_drawinfo, NULL);
#endif
}

futer_canvas *
futer_canvas_create(futer_size_t *fszp, futer_position_t *fpp) {
    futer_canvas *canvasp;

    calloc_and_check(canvasp, 1, sizeof(futer_canvas));

    ONE_OF_FUTYPE(canvasp, FUTYPE_CANVAS);

    futer_drawable_init(canvasp);

    futer_surface_init(canvasp);

    canvasp->s.relayout = futer_canvas_relayout;

    canvasp->d.click    = futer_canvas_click;
    canvasp->d.unclick  = futer_canvas_unclick;
    canvasp->d.recalc   = futer_canvas_recalc;
    canvasp->d.redraw   = futer_canvas_draw;

    canvasp->d.set_size(canvasp, fszp);
    canvasp->d.set_position(canvasp, fpp);

    canvasp->canvas_x  = 0;
    canvasp->canvas_y  = 0;

    canvasp->following = 0;

    canvasp->traits = FUTER_TRAIT_WANT_HITBOX | FUTER_TRAIT_WANT_FRAME
                      | FUTER_TRAIT_SURFACE;

    canvasp->set_canvas_size = futer_canvas_set_canvas_size;

    canvasp->state->draw |= FUTER_S_MUST_RELAYOUT | FUTER_S_MUST_RECALC;

    return canvasp;
}

void futer_canvas_set_canvas_size(
    futer_canvas *canvasp, futer_size_t *fszp
) {
    FUCHECK(canvasp, FUTYPE_CANVAS);
    FUCHECK(fszp, FUTYPE_SIZE);

    canvasp->canvas_size = fszp;

    if (canvasp->canvasbuf)
        canvasp->canvasbuf->v->destroy(canvasp->canvasbuf);

    canvasp->canvasbuf = futer_drawable_create_scratchpad(
        canvasp,
        canvasp->canvas_size->width,
        canvasp->canvas_size->height,
        _root_bpp_t
    );

    canvasp->state->draw |= FUTER_S_MUST_RELAYOUT | FUTER_S_MUST_RECALC;
}

int futer_canvas_follower(void *p, void *s) {
    futer_canvas *canvasp;
    int16_t pointer_x, pointer_y;
    uint16_t pointer_state;

    _p_to_canvasp;

    if (!canvasp->following) return 1;

    pthread_mutex_lock(&futer->mutex.pointer);
    pointer_x     = futer->pointer_x;
    pointer_y     = futer->pointer_y;
    pointer_state = futer->pointer_state;
    pthread_mutex_unlock(&futer->mutex.pointer);

    if (!(pointer_state & FUTER_MOUSE3)) {
        canvasp->following = 0;
        return 1;
    }

    if (pointer_x != canvasp->prev_x || pointer_y != canvasp->prev_y) {
        canvasp->state->draw |= FUTER_S_MUST_REDRAW;
        canvasp->canvas_x += canvasp->prev_x - pointer_x;
        canvasp->canvas_y += canvasp->prev_y - pointer_y;
        futer_drawable_provoke(canvasp, futer_thread_self());
    }

    canvasp->prev_x = pointer_x;
    canvasp->prev_y = pointer_y;

    return 0;
}

void futer_canvas_set_following(futer_canvas *canvasp, int ms) {
    if (!ms) ms = 50;

    canvasp->following = 1;
    pthread_mutex_lock(&futer->mutex.pointer);
    canvasp->prev_x = futer->pointer_x;
    canvasp->prev_y = futer->pointer_y;
    pthread_mutex_unlock(&futer->mutex.pointer);

    canvasp->follower = futer_interval_action_add(
        canvasp, NULL, futer_canvas_follower, ms, FUTER_IVA_NONE
    );
    debugprintf(D_YAY " -> following\n");
}

void futer_canvas_unclick(void *p, futer_event_t *fep) {
    futer_canvas *canvasp;

    _p_to_canvasp;

    canvasp->following = 0;
    debugprintf(
        D_WTF "futer_canvas_unclick(): xy %d, %d\n",
        canvasp->canvas_x,
        canvasp->canvas_y
    );
}

void futer_canvas_click(void *p, futer_event_t *fep) {
    futer_canvas *canvasp;

    _p_to_canvasp;

    /**
     * origin:
     *
     *  canvasp->position->eff_x + (canvasp->size->width / canvasp->xstep / 2)
     *
     */
    switch (fep->code) {
    case 1:
        canvasp->canvas_x += (fep->position->x - canvasp->origin_x);
        canvasp->canvas_y += (fep->position->y - canvasp->origin_y);
        break;
    case 3:
        futer_canvas_set_following(canvasp, 0);
        break;
    default:
        debugprintf(D_MISC "button %d\n", fep->code);
        return;
    };

    debugprintf(
        D_WTF "futer_canvas_click(): xy %d, %d\n",
        canvasp->canvas_x,
        canvasp->canvas_y
    );

    canvasp->d.react(canvasp);
    /* 4 5 rulla, 6 7 sivut, 8 9 back forward */
}
