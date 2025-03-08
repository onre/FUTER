#include "futer.h"
#include "fucros.h"

#include "hershey.h"
#include "font.h"
#include "x11str.h"
#include "smallstamps.h"

#include "drawinfo.h"
#include "print.h"
#include "event.h"

#include "xcb.h"

futer_t *futer;

uint32_t futid_create(void) {
    uint32_t futid;

    pthread_mutex_lock(&futer->mutex.futid_create);

    futid = futer->next_free_futid;
    futer->next_free_futid++;

    pthread_mutex_unlock(&futer->mutex.futid_create);

    return futid;
}

void futer_add_window(futer_window *fwp) {
    if (futer->screen->awindows == futer->screen->nwindows) {
        reallocarray_and_check(futer->screen->windows,
                               futer->screen->nwindows * 2,
                               sizeof(futer_window *));
    }

    futer->screen->windows[futer->screen->nwindows] = fwp;
    futer->screen->nwindows++;
}

void futer_recalc_all_windows(void) {
    debugprintf(D_WTF "WHY\n");
    for (int i = 0; i < futer->screen->nwindows; i++)
        futer_window_recalc(
            (futer_drawable_t *) futer->screen->windows[i]);
}

void futer_draw_all_windows(void) {
    debugprintf(D_WTF "WHY\n");
    for (int i = 0; i < futer->screen->nwindows; i++)
        futer_window_refresh(
            (futer_drawable_t *) futer->screen->windows[i]);
}

futer_screen *futer_get_screen(void) { return futer->screen; }

void futer_deinit(void) { debugprintf(D_MISC "...see you?\n"); }

void futer_yield(void) {
    debugprintf(D_HAPPY
                "~~ Sleeping Beauty emulation mode activated ~~\n");
    while (1)
        pause();
}

void futer_is_now(void) {
    debugprintf(D_MISC "kicking off the interval timer...\n");
    futer_interval_state_set(FUTER_INTERVAL_RUNNING);
    futer_yield();
}

void futer_set_pressed(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);

    futer->pressed              = fdp;
    futer->pressed->state->draw = FUTER_S_MUST_RECALC;
    futer->pressed->refresh(futer->pressed);
    if (futer->pressed->surface)
        futer->pressed->surface->refresh(futer->pressed->surface);
}

void futer_set_focused(void *p) {
    futer_drawable_t *prevfocused;
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);
    prevfocused = NULL;

    if (futer->focused)
        prevfocused = futer->focused;

    futer->focused              = fdp;
    futer->focused->state->draw = FUTER_S_MUST_RECALC;

    if (!prevfocused)
        return;
    prevfocused->state->draw = FUTER_S_MUST_RECALC;
    prevfocused->refresh(prevfocused);
    if (prevfocused->surface)
        prevfocused->surface->refresh(prevfocused->surface);
}

futer_drawable_t *futer_unset_pressed(void) {
    futer_drawable_t *ppressed;

    ppressed       = futer->pressed;
    futer->pressed = NULL;
    if (!ppressed)
        return NULL;
    FUCHECK_DRAWABLE(ppressed);
    ppressed->state->draw = FUTER_S_MUST_RECALC;
    ppressed->refresh(ppressed);
    if (ppressed->surface)
        ppressed->surface->refresh(ppressed->surface);
    return ppressed;
}

futer_window *futer_find_window(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    do {
        fdp = fdp->surface;
        if (fdp->futype == FUTYPE_WINDOW)
            return (futer_window *) fdp;
    } while (fdp->surface != fdp);
    return NULL;
}
