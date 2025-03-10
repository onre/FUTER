#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "smallstamps.h"

#define FUTER_INITIAL_THREADS 8

static pthread_key_t _me_ptr;
static pthread_once_t _me_ptr_once     = PTHREAD_ONCE_INIT;


const static char *_ma1n_colour        = D_MA1N;
const static char *_even7runner_colour = D_EVEN7RUNNER;
const static char *_xcbevent_colour    = D_XC8MASTER;
const static char *_1nterval_colour    = D_1NTERVAL;
const static char *_other_colour       = D_OTHER;

const static char *_ma1n_name          = FUTER_THREAD_NAME_MA1N;
const static char *_xc8master_name     = FUTER_THREAD_NAME_XC8MASTER;
const static char *_even7runner_name   = FUTER_THREAD_NAME_EVEN7RUNNER;
const static char *_1nterval_name      = FUTER_THREAD_NAME_1NTERVAL;
const static char *_other_name         = FUTER_THREAD_NAME_OTHER;

static void futer_thread_me_ptr_set(futer_thread_t **threadp);
static void futer_thread_me_ptr_key_alloc(void);
static void futer_thread_generic_specific_destroy(void *buf);

void futer_thread_usr2_handler(int signum) {
    char *myname;

    calloc_and_check(myname, 1, 32);
    pthread_getname_np(pthread_self(), myname, 31);
    debugprintf(D_RIP "[%s]: USR2! dying...\n", myname);
    free(myname);
    pthread_exit(0);
}

void futer_thread_shutdown(void) {
    debugprintf(D_ANGSTA "KILLING EVERYONE\n");

    for (int i = 0; i < futer->nthreads; i++)
        if (futer->threads[i]->type != FUTER_THREAD_MA1N
            && futer->threads[i]->state != FUTER_THREAD_STATE_NONE
            && futer->threads[i]->thread_id)
            pthread_sigqueue(futer->threads[i]->thread_id, SIGUSR2,
                             (union sigval) 0);

    debugprintf(D_ANGSTA "waiting for everyone to die\n");

    for (int i = 0; i < futer->nthreads; i++)
        if (futer->threads[i]->type != FUTER_THREAD_MA1N)
            pthread_join(futer->threads[i]->thread_id, NULL);

    debugprintf(D_GANGSTA "everyone died\n");
}

void futer_thread_init(void) {
    calloc_and_check(futer->threads, FUTER_INITIAL_THREADS,
                     sizeof(futer_thread_t));
    futer->athreads = FUTER_INITIAL_THREADS;

    futer_thread_create(FUTER_THREAD_MA1N, futer, NULL,
                        "main thread" /* futer->prog->name->bytes */);
    debugprintf(" >>> %16s [%lx]\n", "ma1n", pthread_self());
}

void futer_thread_realloc(void) {
    reallocarray_and_check(futer->threads,
                           futer->athreads + FUTER_INITIAL_THREADS,
                           sizeof(futer_thread_t));
    futer->athreads += FUTER_INITIAL_THREADS;
}

futer_thread_t *futer_thread_get(pthread_t thread_id) {
    for (int i = 0; i < futer->nthreads; i++)
        if (futer->threads[i]->thread_id == thread_id)
            return futer->threads[i];
    return NULL;
}

futer_thread_t *futer_thread_self(void) {
    futer_thread_t **selfp;
    selfp = pthread_getspecific(_me_ptr);
    return *selfp;
}

futer_thread_t *futer_thread_new(futer_thread_type_enum type,
                                 futyped *owner) {
    futer_thread_t *threadp;

    calloc_and_check(threadp, 1, sizeof(futer_thread_t));

    ONE_OF_FUTYPE(threadp, FUTYPE_THREAD);

    threadp->type  = type;
    threadp->owner = owner;
    threadp->state = FUTER_THREAD_STATE_NONE;

    return threadp;
}

void futer_thread_create(futer_thread_type_enum type, void *owner,
                         void *(*func)(void *), char *name) {
    futer_interval_state_t istate;
    futer_thread_t *threadp;
    struct timespec timeout;
    struct timeval now;
    int ret;

    ret = 0;
    memset(&timeout, 0, sizeof(struct timespec));
    memset(&now, 0, sizeof(struct timeval));

    if (type & futer->systhreads)
        futer_panic("duplicate systhread");

    /* stop the tick just in case. */
    istate = futer_interval_state_set(FUTER_INTERVAL_PAUSED);

    pthread_mutex_lock(&futer->mutex.thread_mgmt);

    if (futer->nthreads == futer->athreads)
        futer_thread_realloc();

    threadp                         = futer_thread_new(type, owner);
    threadp->started                = millis();

    futer->threads[futer->nthreads] = threadp;
    futer->nthreads++;

    switch (type) {
    case FUTER_THREAD_EVEN7RUNNER:
        futer->even7runner    = threadp;
        threadp->debug_prefix = _even7runner_colour;
        threadp->name         = strdup(_even7runner_name);
        futer->systhreads &= type;
        break;
    case FUTER_THREAD_XC8MASTER:
        threadp->debug_prefix = _xcbevent_colour;
        threadp->name         = strdup(_xc8master_name);
        futer->systhreads &= type;
        break;
    case FUTER_THREAD_1NTERVAL:
        threadp->debug_prefix = strdup(_1nterval_colour);
        threadp->name         = strdup(_1nterval_name);
        futer->systhreads &= type;
        break;
    case FUTER_THREAD_MA1N:
        threadp->thread_id    = pthread_self();

        threadp->debug_prefix = strdup(_ma1n_colour);
        threadp->name         = strdup(_ma1n_name);
        threadp->state        = FUTER_THREAD_STATE_STARTED;
        futer->systhreads &= type;
        break;
    case FUTER_THREAD_OTHER:
        threadp->debug_prefix = _other_colour;
        threadp->name         = strdup(name);
        break;
    }

    if (func) { /* if no func specified, it's the main thread having
		 * an entry created for itself.
		 *
		 * set thread to starting state, condwait on the state changing.
		 */
        pthread_mutex_lock(&futer->mutex.thread_start);

        threadp->state = FUTER_THREAD_STATE_STARTING;

        ret = pthread_create(&threadp->thread_id, NULL, func, threadp);

        if (ret)
            futer_panic("pthread_create");

        gettimeofday(&now, NULL);

        timeout.tv_sec  = now.tv_sec + FUTER_THREAD_START_TIMEOUT;
        timeout.tv_nsec = now.tv_usec * 1000;

        while (ret != ETIMEDOUT) {
            ret = pthread_cond_timedwait(&futer->condvar.thread_started,
                                         &futer->mutex.thread_start,
                                         &timeout);

            if (threadp->state != FUTER_THREAD_STATE_STARTING)
                break;
        }

        if (ret == ETIMEDOUT)
            NOPE("thread start timed out!");

        INCSTAT(threads);

        pthread_mutex_unlock(&futer->mutex.thread_start);
    } else if (type != FUTER_THREAD_MA1N) {
        NOPE("futer_thread_create with NULL func");
    }

    pthread_mutex_unlock(&futer->mutex.thread_mgmt);

    futer_interval_state_reset(istate);
}

/* set up procmask, name and things like that */
void futer_thread_runner_init(futer_thread_t *me) {
    struct sigaction sa_shutdown;
    sigset_t ignsigs;
    int err;

    pthread_once(&_me_ptr_once, futer_thread_me_ptr_key_alloc);

    memset(&sa_shutdown, 0, sizeof(struct sigaction));

    sa_shutdown.sa_handler = futer_thread_usr2_handler;

    if (sigaction(SIGUSR2, &sa_shutdown, NULL) == -1)
        NOPE("can't set thread shutdown handler");

#ifdef _GNU_SOURCE
    pthread_setname_np(me->thread_id, me->name);
#endif


#ifdef FUTER_DEBUG_ANNOUNCE_THREADS
    debugprintf(" >>> %16s [%lx]\n", me->name, me->thread_id);
#endif

    /* ma1n takes care of these. */
    sigemptyset(&ignsigs);

    sigaddset(&ignsigs, SIGINT);
    sigaddset(&ignsigs, SIGQUIT);
    sigaddset(&ignsigs, SIGHUP);
    sigaddset(&ignsigs, SIGTSTP);
    sigaddset(&ignsigs, SIGCONT);

    err = pthread_sigmask(SIG_BLOCK, &ignsigs, NULL);
    if (err)
        NOPE("could not block all signals");
}

/* call this once the runner is done initializing */
void futer_thread_runner_init_done(futer_thread_t *me) {
    pthread_mutex_lock(&futer->mutex.thread_start);
    me->state = FUTER_THREAD_STATE_STARTED;
    pthread_cond_signal(&futer->condvar.thread_started);
    pthread_mutex_unlock(&futer->mutex.thread_start);
}

futer_thread_t **futer_thread_me_ptr_get(void) {
    return (futer_thread_t **) pthread_getspecific(_me_ptr);
}

static void futer_thread_me_ptr_set(futer_thread_t **threadp) {
    futer_thread_t **mythreadp;
    mythreadp  = pthread_getspecific(_me_ptr);
    *mythreadp = *threadp;
}

static void futer_thread_me_ptr_key_alloc(void) {
    futer_thread_t *threadp;
    pthread_key_create(&_me_ptr, futer_thread_generic_specific_destroy);
    pthread_setspecific(_me_ptr, malloc(sizeof(futer_thread_t *)));

    threadp = futer_thread_get(pthread_self());

    futer_thread_me_ptr_set(&threadp);
}

static void futer_thread_generic_specific_destroy(void *p) { free(p); }
