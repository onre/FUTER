#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "x11str.h"
#include "xcb.h"

static void futer_send_event_to_window_by_xcb_id(
    xcb_window_t xcb_id, futer_drawstate_t drawstate,
    futer_event_type evtype, void *data
);

void futer_xcbevent_init(void) {
    futer_thread_create(
        FUTER_THREAD_XC8MASTER,
        futer,
        futer_xcbevent_thread_run,
        "XC8master"
    );
}

void *futer_xcbevent_thread_run(void *arg) {
    futer_lifecycle_phase_enum lcp;
    futer_thread_t *me;

    me = (futer_thread_t *) arg;

    futer_thread_runner_init(me);
    futer_thread_runner_init_done(me);

    while (1) {
        FUTER_GET_LCP(lcp);
        if (lcp == FUTER_LCP_DYING) pthread_exit(0);

        futer_xcb_wait_for_connection();
        futer_handle_pending_xcb_events();
    }
    pthread_exit(0);
}

static void futer_send_event_to_window_by_xcb_id(
    xcb_window_t xcb_id, futer_drawstate_t drawstate,
    futer_event_type evtype, void *data
) {
    futer_window_t *fwp;
    futer_event_t *fep;

    fwp = futer_get_window_by_xcb_id(xcb_id);

    if (!fwp) {
        debugprintf(D_X "unknown window %d\n", xcb_id);
        return;
    }

    if (drawstate) {
#if 0
        if (fwp->state->draw & drawstate) {
            debugprintf(
                D_DRAW
                "not sending an event for already-pending state\n");
            return;
        }
#endif
        fwp->state->draw |= drawstate;
    }
    fep = futer_event_new(evtype);
    FUCHECK(fep, FUTYPE_EVENT);
    fep->target = (futer_drawable_t *) fwp;
    if (data) fep->data = data;
    futer_event_add(fep, futer_thread_self());
}

void futer_handle_pending_xcb_events(void) {
    xcb_generic_event_t *e;
    xcb_expose_event_t *expose;
    xcb_map_notify_event_t *mapnotify;
    xcb_configure_notify_event_t *cfgnotify;
    xcb_button_press_event_t *pressevent;
    xcb_button_release_event_t *releaseevent;
    xcb_resize_request_event_t *resreq;
    xcb_key_press_event_t *keypress;
    xcb_key_release_event_t *keyrelease;
    xcb_motion_notify_event_t *motionnotify;
    xcb_generic_error_t *error;
#if 0
    xcb_reparent_notify_event_t *reparentnotify;
    xcb_visibility_notify_event_t *visnot;
#endif
    futer_window_t *fwp;
    futer_event_t *fep;
    futer_rect_t *rectp;

    while ((e = xcb_wait_for_event(futer->screen->xcb_conn))) {
        if (!e) /* I/O error, so we are probably shutting down */
            return;

        if (!(e->response_type & ~0x80)) continue;

        fep = NULL;
        fwp = NULL;

        INCSTAT(xcbevents);
#ifdef FUTER_DEBUG_PRINT_XCB_EVENTS
        if (e->response_type != XCB_MOTION_NOTIFY)
            debugprintf(
                D_X "%s\n",
                futer_xevent_to_str(e->response_type & ~0x80)
            );
#endif

        switch (e->response_type & ~0x80) {
        case 0:
            error = (xcb_generic_error_t *) e;

            futer_xcb_state_set(FUTER_XCB_STATE_ERROR);

            futer_handle_xcb_error(error);
#ifdef FUTER_DEBUG_SIGINT_ON_X11_ERRORS
            kill(getpid(), SIGINT);
#endif
            break;
        case XCB_MOTION_NOTIFY:
            motionnotify = (xcb_motion_notify_event_t *) e;
            pthread_mutex_lock(&futer->mutex.pointer);
            futer->pointer_x     = motionnotify->event_x;
            futer->pointer_y     = motionnotify->event_y;
            futer->pointer_state = motionnotify->state;
            pthread_mutex_unlock(&futer->mutex.pointer);
            break;
        case XCB_MAP_NOTIFY:
            mapnotify = (xcb_map_notify_event_t *) e;

            futer_send_event_to_window_by_xcb_id(
                mapnotify->window,
                FUTER_S_ALL_GOOD,
                FUTER_E_MAPPED,
                NULL
            );

            break;
        case XCB_REPARENT_NOTIFY:
#if 0
            reparentnotify = (xcb_reparent_notify_event_t *) e;

            futer_send_event_to_window_by_xcb_id(
                reparentnotify->window, FUTER_S_NEED_REDRAW,
                FUTER_E_REFRESH_REQUEST);
#endif
            break;
        case XCB_EXPOSE:
            expose = (xcb_expose_event_t *) e;

            debugprintf(
                D_PLZ "expose: %d, %d  %dx%d   %d\n",
                expose->x,
                expose->y,
                expose->width,
                expose->height,
                expose->count
            );
            rectp = futer_rect_new(
                expose->x, expose->y, expose->width, expose->height
            );
            futer_send_event_to_window_by_xcb_id(
                expose->window, FUTER_S_ALL_GOOD, FUTER_E_EXPOSED, rectp
            );

            break;
        case XCB_RESIZE_REQUEST:
            resreq = (xcb_resize_request_event_t *) e;
            fwp    = futer_get_window_by_xcb_id(resreq->window);

            if (fwp) {
                debugprintf(
                    D_X "resize to %d x %d plz\n",
                    resreq->width,
                    resreq->height
                );

                if (resreq->width != fwp->size->width
                    || resreq->height != fwp->size->height) {
                    futer_size_t *szp;

                    szp = futer_size_new(resreq->width, resreq->height);

                    futer_send_event_to_window_by_xcb_id(
                        resreq->window,
                        FUTER_S_MUST_RECALC,
                        FUTER_E_RESIZED,
                        szp
                    );
                } else {
                    debugprintf(D_X "resize request to current size?\n"
                    );
                }
            } else {
                debugprintf(
                    D_X "ResizeRequest event for unknown window %d\n",
                    resreq->window
                );
            }
            break;
        case XCB_VISIBILITY_NOTIFY:
#if 0
            visnot = (xcb_visibility_notify_event_t *) e;

            futer_send_event_to_window_by_xcb_id(
                visnot->window, FUTER_S_NEED_RECALC,
                FUTER_E_REFRESH_REQUEST);
#endif

            break;
        case XCB_CONFIGURE_NOTIFY:
            cfgnotify = (xcb_configure_notify_event_t *) e;

            fwp       = futer_get_window_by_xcb_id(cfgnotify->window);

            if (fwp) {
                if (cfgnotify->width != fwp->size->width
                    || cfgnotify->height != fwp->size->height) {

                    futer_send_event_to_window_by_xcb_id(
                        cfgnotify->window,
                        FUTER_S_MUST_RECALC,
                        FUTER_E_RESIZED,
                        futer_size_new(
                            cfgnotify->width, cfgnotify->height
                        )
                    );
                }
            } else {
                debugprintf(
                    D_X "ConfigureNotify event for unknown window %d\n",
                    cfgnotify->window
                );
            }
            break;
        case XCB_BUTTON_RELEASE:
            releaseevent = (xcb_button_release_event_t *) e;
            fwp = futer_get_window_by_xcb_id(releaseevent->event);
            if (fwp) {
                xcb_button_release_event_t *ne;

                calloc_and_check(
                    ne, 1, sizeof(xcb_button_release_event_t)
                );

                memcpy(ne, e, sizeof(xcb_button_release_event_t));

                fep           = futer_event_new(FUTER_E_BUTTON_RELEASE);
                fep->data     = ne;
                fep->datalen  = sizeof(xcb_button_release_event_t);
                fep->position = futer_position_new(
                    releaseevent->event_x, releaseevent->event_y
                );
                fep->target = fwp;

                futer_event_add(fep, futer_thread_self());
            } else {
                debugprintf(
                    D_X "unknown window %d\n", releaseevent->event
                );
            }
            break;
        case XCB_BUTTON_PRESS:
            pressevent = (xcb_button_press_event_t *) e;
            fwp        = futer_get_window_by_xcb_id(pressevent->event);
#ifdef FUTER_DEBUG_PRINT_EVENTS
            debugprintf(
                D_X "button press event detail: %d\n",
                pressevent->detail
            );
#endif
            if (fwp) {
                xcb_button_press_event_t *ne;

                calloc_and_check(
                    ne, 1, sizeof(xcb_button_press_event_t)
                );

                memcpy(ne, e, sizeof(xcb_button_press_event_t));

                fep           = futer_event_new(FUTER_E_BUTTON_PRESS);
                fep->data     = ne;
                fep->datalen  = sizeof(xcb_button_press_event_t);
                fep->code     = pressevent->detail;
                fep->position = futer_position_new(
                    pressevent->event_x, pressevent->event_y
                );
                fep->target = fwp;

                futer_event_add(fep, futer_thread_self());
            } else {
                debugprintf(
                    D_X "unknown window %d\n", pressevent->event
                );
            }
            break;
        case XCB_KEY_PRESS:
            keypress  = (xcb_key_press_event_t *) e;

            fep       = futer_event_new(FUTER_E_KEYDOWN);
            fep->code = keypress->detail;
            if (futer->focused) fep->target = futer->focused;
            else
                fep->target =
                    futer_get_window_by_xcb_id(keypress->event);


            if (fep->target) futer_event_add(fep, futer_thread_self());
            break;
        case XCB_KEY_RELEASE:
            keyrelease = (xcb_key_release_event_t *) e;

            fep        = futer_event_new(FUTER_E_KEYUP);
            fep->code  = keyrelease->detail;
            if (futer->focused) fep->target = futer->focused;
            else
                fep->target =
                    futer_get_window_by_xcb_id(keyrelease->event);

            if (fep->target) futer_event_add(fep, futer_thread_self());
            break;
        default:
            break;
        }

        if (e) free(e);

        futer_flush();
        futer_xcb_wait_for_connection();
    }

    __builtin_unreachable();
}
