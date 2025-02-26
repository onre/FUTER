#include "futer.h"
#include "../flucky-luke.h"
#include "futypes.h"
#include "event.h"

futer_event **futer_event_q;

static futer_event **futer_event_q_w, **futer_event_q_r,
    *futer_event_q_head, *futer_event_q_tail;
static size_t futer_event_q_len;
static futer_event_state_t futer_evsys_state;

void futer_event_init(size_t qlen) {
    futer_event_q_len = qlen;

    calloc_and_check(futer_event_q, futer_event_q_len,
                     sizeof(futer_event *));

    futer_event_q_head = futer_event_q[0];
    futer_event_q_tail = futer_event_q[futer_event_q_len - 1];

    futer_event_q_w    = &futer_event_q_head;
    futer_event_q_r    = &futer_event_q_head;

    futer_evsys_state  = FUTER_EVSYS_INITIALIZED;
}

void futer_events_start(void) {
    if (futer_evsys_state == FUTER_EVSYS_INITIALIZED)
        futer_evsys_state = FUTER_EVSYS_READY;
}

void futer_events_stop(void) {
    if (futer_evsys_state >= FUTER_EVSYS_READY)
        futer_evsys_state = FUTER_EVSYS_INITIALIZED;
}

void futer_event_add(futer_event *e) {
    FUCHECK(e, FUTYPE_EVENT);

    if (futer_evsys_state == FUTER_EVSYS_FULL) {
        eprintf("-- event queue full!\n");
        return;
    }
    if (futer_evsys_state < FUTER_EVSYS_READY) {
        free(e);
        return;
    }

    *futer_event_q_w = e;

    if (futer_event_q_w == &futer_event_q_tail) {
        if (futer_event_q_r == &futer_event_q_head) {
            eprintf("-- event queue full\n");
            futer_evsys_state = FUTER_EVSYS_FULL;
        } else {
            futer_event_q_w = &futer_event_q_head;
        }
    } else {
        if (futer_event_q_w + 1 == futer_event_q_r) {
            eprintf("-- event queue full\n");
            futer_evsys_state = FUTER_EVSYS_FULL;
        } else {
            futer_event_q_w++;
        }
    }
}

futer_event *futer_event_get(void) {
    futer_event *ret;

    if (futer_evsys_state < FUTER_EVSYS_READY) {
        return NULL;
    }

    if (futer_event_q_r == futer_event_q_w)
        return NULL;

    ret = *futer_event_q_r;

    if (futer_event_q_r == &futer_event_q_tail)
        futer_event_q_r = &futer_event_q_head;
    else
        futer_event_q_r++;

    if (futer_evsys_state == FUTER_EVSYS_FULL)
        futer_evsys_state = FUTER_EVSYS_READY;

    return ret;
}

void futer_events_process(void) {
    futer_event *e;
    futer_window *fwp;
    int cnt;

    if (futer_evsys_state < FUTER_EVSYS_READY) {
        return;
    }

    cnt = 0;

    while ((e = futer_event_get())) {
        switch (e->type) {
        case FUTER_E_REFRESH_REQUEST:
        case FUTER_E_REDRAW_REQUEST:
            futer_window_process_event(e->sender->window, e);
            break;
        case FUTER_E_BUTTON_PRESS:
        case FUTER_E_BUTTON_RELEASE:
            fwp = (futer_window *) e->data;
            futer_window_process_event(fwp, e);
            free(e->pos);
            break;
        default:
            break;
        }
        free(e);
        cnt++;
    }

    if (cnt)
        dprintf(D_FUTER "processed %d events\n", cnt);
}
