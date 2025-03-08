#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "smallstamps.h"

#define FUTER_INITIAL_THREADS 8

static pthread_key_t _debug_prefix;
static pthread_key_t _millis_spent;

static pthread_once_t _debug_prefix_once = PTHREAD_ONCE_INIT;
static pthread_once_t _millis_spent_once = PTHREAD_ONCE_INIT;

const static char *_even7runner_colour   = D_EVEN7RUNNER;
const static char *_xcbevent_colour      = D_XCBEVENT;
const static char *_intervalz_colour     = D_INTERVALZ;
const static char *_others_colour        = D_OTHERS;
const static char *_no_colour            = D_NO;

static void futer_thread_millis_spent_key_alloc(void);
static void futer_thread_debug_prefix_key_alloc(void);
static void futer_thread_generic_specific_destroy(void *buf);

void futer_thread_usr2_handler(int signum) {
    dprintf(D_LOL "USR2! rip me\n");
    pthread_exit(0);
}

void futer_thread_quit(void) {
    dprintf(D_THREAD "sending USR2\n");
    for (int i = 0; i < futer->nthreads; i++)
        pthread_sigqueue(futer->threads[i]->thread_id, SIGUSR2,
                         (union sigval) 0);
    dprintf(D_ANGSTA "waiting for everyone to die\n");
    for (int i = 0; i < futer->nthreads; i++)
        pthread_join(futer->threads[i]->thread_id, NULL);
    dprintf(D_GANGSTA "everyone died\n");
}

void futer_thread_init(void) {
    calloc_and_check(futer->threads, FUTER_INITIAL_THREADS,
                     sizeof(futer_thread_t));
    futer->athreads = FUTER_INITIAL_THREADS;
}

void futer_thread_realloc(void) {
    reallocarray_and_check(futer->threads,
                           futer->athreads + FUTER_INITIAL_THREADS,
                           sizeof(futer_thread_t));
    futer->athreads += FUTER_INITIAL_THREADS;
}

futer_thread_t *futer_thread_new(futer_thread_type_enum type,
                                 futyped *owner) {
    futer_thread_t *threadp;

    calloc_and_check(threadp, 1, sizeof(futer_thread_t));

    ONE_OF_FUTYPE(threadp, FUTYPE_THREAD);

    threadp->type  = type;
    threadp->owner = owner;

    return threadp;
}

void futer_thread_create(futer_thread_type_enum type, void *owner,
                         void *(*func)(void *), char *name) {
    futer_thread_t *threadp;
    int ret;

    if (type & futer->systhreads)
        futer_panic("duplicate systhread");

    futer_interval_off();

    pthread_mutex_lock(&futer->mutex.threadmgmt);

    if (futer->nthreads == futer->athreads)
        futer_thread_realloc();

    threadp                         = futer_thread_new(type, owner);
    threadp->started                = millis();
    threadp->owner                  = owner;
    threadp->name                   = strdup(name);

    futer->threads[futer->nthreads] = threadp;
    futer->nthreads++;

    ret = pthread_create(&threadp->thread_id, NULL, func, threadp);

    if (ret)
        futer_panic("pthread_create");

    futer->systhreads &= type;

    if (type == FUTER_THREAD_FUEVENT)
        futer->even7runner = threadp;

    switch (type) {
    case FUTER_THREAD_FUEVENT:
        break;
    case FUTER_THREAD_XCBEVENT:
        break;
    case FUTER_THREAD_INTERVAL:
        break;
    case FUTER_THREAD_OTHER:
        break;
    }

    INCSTAT(threads);

    pthread_mutex_unlock(&futer->mutex.threadmgmt);

    futer_interval_on();
}

void futer_thread_runner_init(futer_thread_t *me) {
    struct sigaction usr2act;
    sigset_t ignsigs;
    int err;

#ifndef _GNU_SOURCE
#define pthread_setname_np()
#endif

    pthread_once(&_debug_prefix_once,
                 futer_thread_debug_prefix_key_alloc);
#if 0
    pthread_once(&_millis_spent_once,
                 futer_thread_millis_spent_key_alloc);
#endif

    switch (me->type) {
    case FUTER_THREAD_FUEVENT:
        pthread_setspecific(_debug_prefix, _even7runner_colour);
        pthread_setname_np(me->thread_id, "even7runner");
        break;
    case FUTER_THREAD_XCBEVENT:
        pthread_setspecific(_debug_prefix, _xcbevent_colour);
        pthread_setname_np(me->thread_id, "xcbevent");
        break;
    case FUTER_THREAD_INTERVAL:
        pthread_setspecific(_debug_prefix, _intervalz_colour);
        pthread_setname_np(me->thread_id, "interval");
        break;
    default:
        pthread_setspecific(_debug_prefix, _others_colour);
        pthread_setname_np(me->thread_id, "other");
        break;
    }

#ifdef FUTER_DEBUG_ANNOUNCE_THREADS
    dprintf(
        D_PLZ
        "I... think I might be a \"%s[%ld]\", if that makes any sense\n",
        me->name, me->thread_id);
#endif

    sigemptyset(&ignsigs);
    sigaddset(&ignsigs, SIGQUIT);
    sigaddset(&ignsigs, SIGSTOP);

    err = pthread_sigmask(SIG_BLOCK, &ignsigs, NULL);
    if (err)
        NOPE("could not block QUIT and STOP");

    memset(&usr2act, 0, sizeof(struct sigaction));

    sigemptyset(&usr2act.sa_mask);
    sigaddset(&usr2act.sa_mask, SIGUSR2);
    usr2act.sa_handler = futer_thread_usr2_handler;
    if (pthread_sigmask(SIG_UNBLOCK, &usr2act.sa_mask, NULL) == -1)
        NOPE("can't unblock USR2");
    if (sigaction(SIGUSR2, &usr2act, NULL) == -1)
        NOPE("can't set USR2 handler");
}

const char *futer_thread_debug_prefix_get(void) {
    return (const char *) pthread_getspecific(_debug_prefix);
}

static void futer_thread_debug_prefix_key_alloc(void) {
    pthread_key_create(&_debug_prefix, NULL);
}

uint64_t *futer_thread_millis_spent_get(void) {
    return (uint64_t *) pthread_getspecific(_debug_prefix);
}

static void futer_thread_millis_spent_key_alloc(void) {
    pthread_key_create(&_millis_spent,
                       futer_thread_generic_specific_destroy);
}

static void futer_thread_generic_specific_destroy(void *p) { free(p); }
