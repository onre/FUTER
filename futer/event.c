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
    futer_thread_create(
        FUTER_THREAD_EVEN7RUNNER, futer, futer_event_thread_run,
        "even7runner: i'm a robot, beep, boop -[8)][==]");
}

#if 0
void futer_event_wakeup(void) {
    if (futer->even7runner
        && pthread_self() != futer->even7runner->thread_id)
        pthread_sigqueue(futer->even7runner->thread_id, SIGUSR1,
                         (union sigval) 0);
}
#endif

void *futer_event_thread_run(void *arg) {
    futer_lifecycle_phase_enum lcp;
    futer_thread_t *me;

    me = (futer_thread_t *) arg;

    futer_thread_runner_init(me);

    me->state = FUTER_THREAD_STATE_STARTED;

    pthread_cond_signal(&futer->condvar.thread_started);

    /* this starting arrangement will handily block all the event
     * traffic generating activity in the program until we have an
     * actual XCB connection.
     */
    pthread_mutex_lock(&futer->mutex.event_q);
    futer->event_system_state = FUTER_EVSYS_INITIALIZED;

    FUTER_GET_LCP(lcp);

    while (lcp < FUTER_GS_XCB_CONNECTED) {
        pthread_cond_wait(&futer->condvar.lcp_changed,
                          &futer->mutex.event_q);
        FUTER_GET_LCP(lcp);
    }
    pthread_mutex_unlock(&futer->mutex.event_q);

    while (1) {
        pthread_mutex_lock(&futer->mutex.events_pending);
        while (futer->event_q_r == futer->event_q_w)
            pthread_cond_wait(&futer->condvar.events_pending,
                              &futer->mutex.events_pending);
        pthread_mutex_unlock(&futer->mutex.events_pending);

        INCSTAT(eventrunnerwakeups);

        futer_event_process();
        INCSTAT(events);
    }

    __builtin_unreachable();
}

void futer_event_destroy(futer_event *fep) {
    if (fep->position)
        free(fep->position);
    if (fep->data)
        free(fep->data);
    free(fep);
}

/**
 * make a copy of an event and its dependents.
 * @param futer_event *srceventp the event to copy
 * @return futer_event* the newly created copy
 *
 * the function creates a copy of the position object, if found. also
 * datalen bytes of data are copied to then ew event.
 */
futer_event *futer_event_copy(futer_event *srceventp) {
    futer_event *eventp;

    calloc_and_check(eventp, 1, sizeof(futer_event));
    OF_FUTYPE(eventp, FUTYPE_EVENT);

    eventp->type   = srceventp->type;
    eventp->target = srceventp->target;
    eventp->code   = srceventp->code;
    eventp->when   = millis();

    if (srceventp->position)
        eventp->position = futer_position_copy(srceventp->position);

    if (srceventp->datalen) {
        eventp->datalen = srceventp->datalen;

        calloc_and_check(eventp->data, 1, eventp->datalen);
        memcpy(eventp->data, srceventp->data, eventp->datalen);
    }

    return eventp;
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

/**
 * start the internal event processing.
 * TODO: mutex
 */
void futer_events_start(void) {
    if (futer->event_system_state == FUTER_EVSYS_INITIALIZED)
        futer->event_system_state = FUTER_EVSYS_READY;
}

/**
 * stop the internal event processing.
 * TODO: mutex
 */
void futer_events_stop(void) {
    if (futer->event_system_state >= FUTER_EVSYS_READY)
        futer->event_system_state = FUTER_EVSYS_INITIALIZED;
}

/**
 * add an event to the queue.
 * @param futer_event *e the event object
 * @param void *origin the entity responsible for initiating the event
 */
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

    pthread_mutex_lock(&futer->mutex.event_q);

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

    pthread_cond_signal(&futer->condvar.events_pending);

    pthread_mutex_unlock(&futer->mutex.event_q);
}

/**
 * get an event from the ring buffer.
 * @return futer_event_t the event
 */
futer_event *futer_event_get(void) {
    futer_event *ret;

    if (futer->event_system_state < FUTER_EVSYS_READY) {
        return NULL;
    }

    if (futer->event_q_r == futer->event_q_w)
        return NULL;

    pthread_mutex_lock(&futer->mutex.event_q);
    ret = *futer->event_q_r;

    if (futer->event_q_r == futer->event_q_tail)
        futer->event_q_r = futer->event_q_head;
    else
        futer->event_q_r++;

    if (futer->event_system_state == FUTER_EVSYS_FULL)
        futer->event_system_state = FUTER_EVSYS_READY;
    pthread_mutex_unlock(&futer->mutex.event_q);

    return ret;
}

/**
 * process events from the event_q until it's empty.
 * @return int how many events were processed
 */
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

        debugprintf(D_EV "%s\n" D_NO, estr);
        free(estr);
#endif
        switch (fep->type) {
        case FUTER_E_MAPPED:
        case FUTER_E_RESIZED:
        case FUTER_E_EXPOSED:
        case FUTER_E_BUTTON_PRESS:
        case FUTER_E_BUTTON_RELEASE:
        case FUTER_E_KEYDOWN:
        case FUTER_E_KEYUP:
        case FUTER_E_PROVOCATION:
            fdp = (futer_drawable_t *) fep->target;
            if (fdp->process_event)
                fdp->process_event(fdp, fep);
            break;
        case FUTER_E_REDRAW_REQUEST:
        case FUTER_E_REFRESH_REQUEST:
            debugprintf(D_WTF "<< legacy redraw/refresh event >>\n");
            break;
        default:
            debugprintf(D_LOL "lol no idea what is event type %d\n",
                        fep->type);
            break;
        }
        return 1;
    } else
        return 0;
}
