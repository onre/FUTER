#include "futer.h"
#include "fucros.h"

#include "event.h"
#include "smallstamps.h"

static struct sigaction futer_interval_saalrm;
static struct itimerval futer_interval_it;
static enum futer_interval_state {
    FUTER_INTERVAL_UNINITIALIZED,
    FUTER_INTERVAL_INITIALIZED,
    FUTER_INTERVAL_RUNNING,
    FUTER_INTERVAL_PAUSED,
} futer_interval_state;

/* void futer_interval_handler(int signum) */


void *futer_interval_thread_run(void *arg) {
    futer_thread_t *me;
    int sig;
    int err;

    me = (futer_thread_t *) arg;

#ifdef FUTER_DEBUG_PERFORMANCE
    uint64_t t_start, time_spent;

    t_start = micros();
#endif

    futer_thread_runner_init(me);

#ifdef _GNU_SOURCE
    pthread_setname_np(me->thread_id, "1n73rv4lz");
#endif

    sigaddset(&me->sigset, SIGALRM);

    while (1) {
        err = sigwait(&me->sigset, &sig);

        if (err) {
            perror("sigwait");
            continue;
        }

        if (sig != SIGALRM) {
            dprintf(D_GANGSTA "it's not a real alarm\n");
            continue;
        }

        if (futer_interval_state < FUTER_INTERVAL_INITIALIZED
            || futer_interval_state == FUTER_INTERVAL_PAUSED)
            continue;

        futer_binding_interval_handler(sig);

#ifdef FUTER_DEBUG_PERFORMANCE
        time_spent = micros() - t_start;

        dprintf(D_PROF "iv handler: %ld.%06ld seconds\n",
                time_spent / (uint64_t) 1000000,
                (time_spent % 1000000));
#endif

        futer->stats.ticks++;

#ifdef FUTER_DEBUG_MADNESS
        if (futer->stats.ticks && !(futer->stats.ticks % 100)) {
            if (!(futer->stats.ticks % 1000))
                dprintf(D_MEGADOPE "%ld iv's handled so far...\n",
                        futer->stats.ticks);
            else
                dprintf(D_DOPE "%ld iv's handled so far...\n",
                        futer->stats.ticks);
        } else {
            switch (futer->stats.ticks % 50) {
            case 0:
                dprintf(D_PAD D_WOW "\r");
                break;
            case 10:
                dprintf(D_PAD D_YAY "\r");
                break;
            case 20:
                dprintf(D_PAD D_WHEE "\r");
                break;
            case 30:
                dprintf(D_PAD D_MEH "\r");
                break;
            case 40:
                dprintf(D_PAD D_HOORAY "\r");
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

    futer_thread_create(FUTER_THREAD_INTERVAL, futer,
                        futer_interval_thread_run,
                        "bindage enthusiast");

    futer_interval_state = FUTER_INTERVAL_INITIALIZED;
}

void futer_interval_off(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED)
        return;

    futer_interval_state                  = FUTER_INTERVAL_PAUSED;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = 0;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = 0;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
}

void futer_interval_on(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED)
        return;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = (1000 / FUTER_HZ) * 1000;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = (1000 / FUTER_HZ) * 1000;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
    futer_interval_state = FUTER_INTERVAL_RUNNING;
}
