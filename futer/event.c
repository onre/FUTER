#include "futer.h"
#include "fucros.h"
#include "futypes.h"
#include "event.h"
#include "os.h"
#include "smallstamps.h"

/**
 * the semantic(s): the event ORIGIN is either requesting the TARGET
 * to do something or letting TARGET know of something that might
 * affect it.
 *
 * thus, a drawable requests the futer_window for a redraw - it's implied
 * that the drawable wants itself to be redrawn, not that the futer_window
 * should redraw itself.
 *
 * ...so, in case of server events, the window could ask FUTER to
 * redraw itself? given the void-pointerness of things, FUTER could be
 * the ->surface element of all top-level drawables (futer_windows and
 * the like)
 *
 */

void futer_event_thread_init(void) {
    futer_thread_create(FUTER_THREAD_FUEVENT, futer,
                        futer_event_thread_run,
                        "i'm a robot, beep, boop -[8)][==]");
}

void futer_event_thread_wakeup_handler(int signum) {
    INCSTAT(eventrunnerwakeups);
    futer_event_thread_iterate();
}

void futer_event_wakeup(void) {
    if (futer->even7runner
        && pthread_self() != futer->even7runner->thread_id)
        pthread_sigqueue(futer->even7runner->thread_id, SIGUSR1,
                         (union sigval) 0);
}

void *futer_event_thread_run(void *arg) {
    struct sigaction usr1act;
    futer_thread_t *me;

    me = (futer_thread_t *) arg;

    futer_thread_runner_init(me);

    memset(&usr1act, 0, sizeof(struct sigaction));

    sigemptyset(&usr1act.sa_mask);
    sigaddset(&usr1act.sa_mask, SIGINT);
    usr1act.sa_handler = futer_event_thread_wakeup_handler;

    if (sigaction(SIGHUP, &usr1act, NULL) == -1)
        NOPE("can't set SIGINT handler");

    pthread_mutex_lock(&futer->mutex.eventq);
    futer->event_system_state = FUTER_EVSYS_INITIALIZED;
    pthread_mutex_unlock(&futer->mutex.eventq);

    do {
        futer_lifecycle_phase_enum lcp;

        FUTER_GET_LCP(lcp);

        if (lcp >= FUTER_GS_XCB_CONNECTED)
            break;

        usleep((1000 / FUTER_HZ) * 1000);
    } while (1);

    while (1)
        if (!futer_event_thread_iterate())
            usleep((1000 / FUTER_HZ) * 1000);

    __builtin_unreachable();
}

int futer_event_thread_iterate(void) {
    /* futer_flush(); */
    return futer_event_process();
}

void futer_event_destroy(futer_event *fep) {
    if (fep->position)
        free(fep->position);
    if (fep->data)
        free(fep->data);
    free(fep);
}

futer_event *futer_event_copy(futer_event *srcfep) {
    futer_event *fep;

    calloc_and_check(fep, 1, sizeof(futer_event));
    OF_FUTYPE(fep, FUTYPE_EVENT);

    fep->type   = srcfep->type;
    fep->target = srcfep->target;
    fep->code   = srcfep->code;
    fep->when   = millis();

    if (srcfep->position)
        fep->position = futer_position_copy(srcfep->position);

    if (srcfep->datalen) {
        fep->datalen = srcfep->datalen;

        calloc_and_check(fep->data, 1, fep->datalen);
        memcpy(fep->data, srcfep->data, fep->datalen);
    }

    return fep;
}

futer_event *futer_event_new(futer_event_type type) {
    futer_event *fep;

    calloc_and_check(fep, 1, sizeof(futer_event));
    OF_FUTYPE(fep, FUTYPE_EVENT);

    fep->type = type;
    fep->when = millis();

    return fep;
}

void futer_event_init(size_t qlen) {
    if (!futer)
        NOPE("go away");

    if (futer->event_system_state)
        NOPE("attempting to reinitialize event system");

    futer->event_q_len = qlen;

    calloc_and_check(futer->event_q, futer->event_q_len,
                     sizeof(futer_event *));

    futer->event_q_head = &futer->event_q[0];
    futer->event_q_tail = &futer->event_q[futer->event_q_len - 1];

    futer->event_q_w    = futer->event_q_head;
    futer->event_q_r    = futer->event_q_head;

    futer_event_thread_init();
}

void futer_events_start(void) {
    if (futer->event_system_state == FUTER_EVSYS_INITIALIZED)
        futer->event_system_state = FUTER_EVSYS_READY;
}

void futer_events_stop(void) {
    if (futer->event_system_state >= FUTER_EVSYS_READY)
        futer->event_system_state = FUTER_EVSYS_INITIALIZED;
}

void futer_event_add(futer_event *e, void *origin) {
    FUCHECK(e, FUTYPE_EVENT);

    if (futer->event_system_state == FUTER_EVSYS_FULL) {
        eprintf("-- event queue full!\n");
        return;
    }

    if (futer->event_system_state < FUTER_EVSYS_READY) {
        free(e);
        return;
    }

    pthread_mutex_lock(&futer->mutex.eventq);

    e->origin         = origin;

    *futer->event_q_w = e;

    if (futer->event_q_w == futer->event_q_tail) {
        if (futer->event_q_r == futer->event_q_head) {
            eprintf("-- event queue full\n");
            futer->event_system_state = FUTER_EVSYS_FULL;
        } else {
            futer->event_q_w = futer->event_q_head;
        }
    } else {
        if (futer->event_q_w + 1 == futer->event_q_r) {
            eprintf("-- event queue full\n");
            futer->event_system_state = FUTER_EVSYS_FULL;
        } else {
            futer->event_q_w++;
        }
    }
    pthread_mutex_unlock(&futer->mutex.eventq);
    futer_event_wakeup();
}

futer_event *futer_event_get(void) {
    futer_event *ret;

    if (futer->event_system_state < FUTER_EVSYS_READY) {
        return NULL;
    }

    if (futer->event_q_r == futer->event_q_w)
        return NULL;

    pthread_mutex_lock(&futer->mutex.eventq);
    ret = *futer->event_q_r;

    if (futer->event_q_r == futer->event_q_tail)
        futer->event_q_r = futer->event_q_head;
    else
        futer->event_q_r++;

    if (futer->event_system_state == FUTER_EVSYS_FULL)
        futer->event_system_state = FUTER_EVSYS_READY;
    pthread_mutex_unlock(&futer->mutex.eventq);

    return ret;
}

int futer_event_process(void) {
    futer_event *fep;

    if (futer->event_system_state < FUTER_EVSYS_READY) {
        return 0;
    }

    fep = futer_event_get();

    if (fep) {
        futer_drawable_t *fdp;
#ifdef FUTER_DEBUG_PRINT_EVENTS
        char *estr = FUPRINT(fep);

        dprintf(D_EV "%s\n" D_NO, estr);
        free(estr);
#endif
        switch (fep->type) {
        case FUTER_E_REFRESH_REQUEST:
        case FUTER_E_REDRAW_REQUEST:
        case FUTER_E_MAPPED:
        case FUTER_E_RESIZED:
        case FUTER_E_EXPOSED:
        case FUTER_E_BUTTON_PRESS:
        case FUTER_E_BUTTON_RELEASE:
        case FUTER_E_KEYDOWN:
        case FUTER_E_KEYUP:
            fdp = (futer_drawable_t *) fep->target;
            if (fdp->process_event)
                fdp->process_event(fdp, fep);
            break;
        default:
            dprintf(D_LOL "lol no idea what is event type %d\n",
                    fep->type);
            break;
        }
        INCSTAT(events);
        return 1;
    } else
        return 0;
}
