#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "xcb.h"

void futer_init(char *progname) {
    if (futer) futer_panic("god has schizophrenia");

    calloc_and_check(futer, 1, sizeof(futer_t));

    ONE_OF_FUTYPE(futer, FUTYPE_FUTER);

    futer->started = time(NULL);

    pthread_mutex_init(&futer->mutex.event_q, NULL);
    pthread_mutex_init(&futer->mutex.futid_create, NULL);
    pthread_mutex_init(&futer->mutex.thread_mgmt, NULL);
    pthread_mutex_init(&futer->mutex.thread_start, NULL);
    pthread_mutex_init(&futer->mutex.interval_state, NULL);
    pthread_mutex_init(&futer->mutex.stats, NULL);
    pthread_mutex_init(&futer->mutex.lcp, NULL);
    pthread_mutex_init(&futer->mutex.events_pending, NULL);
    pthread_mutex_init(&futer->mutex.pointer, NULL);
    pthread_mutex_init(&futer->mutex.xcbstate, NULL);

    pthread_cond_init(&futer->condvar.thread_started, NULL);
    pthread_cond_init(&futer->condvar.events_pending, NULL);
    pthread_cond_init(&futer->condvar.lcp_changed, NULL);
    pthread_cond_init(&futer->condvar.xcbstate_changed, NULL);

    FUTER_SET_LCP(FUTER_LCP_INITIALIZING);

    futer->next_free_futid = 1;

    calloc_and_check(futer->prog, 1, sizeof(futer_prog_t));

    ONE_OF_FUTYPE(futer->prog, FUTYPE_PROG);

    futer_signal_init();
    futer_thread_init();

    futer_event_init(FUTER_EVSYS_Q_LEN);

    futer_binding_init();
    futer_interval_init();

    futer_xcb_init();

    FUTER_SET_LCP(FUTER_LCP_XCB_CONNECTED);

    futer_font_hershey_init(NULL);
    futer_set_default_style(NULL);

    futer->prog->name        = futer_string_new(progname);
    futer->zero_position     = futer_position_new(0, 0);
    futer->default_placement = futer_placement_new(
        FUTER_PLACEMENT_GRAVITATIONAL,
        FUTER_X_ORIGIN_LEFT,
        FUTER_Y_ORIGIN_TOP,
        FUTER_POS_H_LEFT,
        FUTER_POS_V_TOP
    );

    FUTER_SET_LCP(FUTER_LCP_READY);
}
