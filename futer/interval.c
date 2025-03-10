#include "futer.h"
#include "fucros.h"
#include "os.h"

#include "event.h"
#include "smallstamps.h"

static struct sigaction futer_interval_saalrm;
static struct itimerval futer_interval_it;

static enum futer_interval_state_t futer_interval_state;

static void futer_interval_off(void);
static void futer_interval_on(void);
static void futer_interval_state_apply(void);

void *futer_interval_thread_run(void *arg) {
    futer_lifecycle_phase_enum lcp;
    futer_thread_t *me;
    int sig;
    int err;

    me = (futer_thread_t *) arg;

    futer_thread_runner_init(me);

    sigaddset(&me->sigset, SIGALRM);

    me->state = FUTER_THREAD_STATE_STARTED;

    pthread_cond_signal(&futer->condvar.thread_started);

    while (1) {
        err = sigwait(&me->sigset, &sig);

        if (err) {
            perror("sigwait");
            continue;
        }

        if (sig != SIGALRM) {
            debugprintf(D_GANGSTA "it's not a real alarm\n");
            continue;
        }

        if (futer_interval_state < FUTER_INTERVAL_INITIALIZED
            || futer_interval_state == FUTER_INTERVAL_PAUSED)
            continue;

        futer_binding_interval_handler(sig);

        futer->stats.ticks++;

#ifdef FUTER_DEBUG_MADNESS
        if (futer->stats.ticks && !(futer->stats.ticks % 100)) {
            if (!(futer->stats.ticks % 1000))
                debugprintf(D_MEGADOPE "%ld iv's handled so far...\n",
                            futer->stats.ticks);
            else
                debugprintf(D_DOPE "%ld iv's handled so far...\n",
                            futer->stats.ticks);
        } else {
            switch (futer->stats.ticks % 50) {
            case 0:
                debugprintf(D_PAD D_WOW "\r");
                break;
            case 10:
                debugprintf(D_PAD D_YAY "\r");
                break;
            case 20:
                debugprintf(D_PAD D_WHEE "\r");
                break;
            case 30:
                debugprintf(D_PAD D_MEH "\r");
                break;
            case 40:
                debugprintf(D_PAD D_HOORAY "\r");
                break;
            default:
                break;
            }
        }
#endif
    }
}

void futer_interval_init(void) {
    memset(&futer_interval_saalrm, 0, sizeof futer_interval_saalrm);
    memset(&futer_interval_it, 0, sizeof futer_interval_it);

    futer_thread_create(FUTER_THREAD_1NTERVAL, futer,
                        futer_interval_thread_run,
                        "bindage_enthusiast_88");

    futer_interval_state = FUTER_INTERVAL_INITIALIZED;
}

static void futer_interval_off(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED)
        return;

    futer_interval_state                  = FUTER_INTERVAL_PAUSED;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = 0;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = 0;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
}

static void futer_interval_on(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED)
        return;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = (1000 / FUTER_HZ) * 1000;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = (1000 / FUTER_HZ) * 1000;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
    futer_interval_state = FUTER_INTERVAL_RUNNING;
}

futer_interval_state_t
futer_interval_state_set(futer_interval_state_t state) {
    futer_interval_state_t prevstate;

    pthread_mutex_lock(&futer->mutex.interval_state);

    prevstate            = futer_interval_state;

    futer_interval_state = state;
    futer_interval_state_apply();

    pthread_mutex_unlock(&futer->mutex.interval_state);

    return prevstate;
}

void futer_interval_state_reset(futer_interval_state_t state) {
    pthread_mutex_lock(&futer->mutex.interval_state);

    futer_interval_state = state;
    futer_interval_state_apply();

    pthread_mutex_unlock(&futer->mutex.interval_state);
}

static void futer_interval_state_apply(void) {
    if (futer_interval_state == FUTER_INTERVAL_RUNNING)
        futer_interval_on();
    else if (futer_interval_state == FUTER_INTERVAL_PAUSED)
        futer_interval_off();
}
