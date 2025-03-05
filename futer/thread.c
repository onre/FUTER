#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "smallstamps.h"

#define FUTER_INITIAL_THREADS 8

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

    INCSTAT(threads);

    pthread_mutex_unlock(&futer->mutex.threadmgmt);

    futer_interval_on();
}

void futer_thread_runner_init(futer_thread_t *me) {
    sigset_t ignsigs;
    int err;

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

    sigemptyset(&me->sigset);
}
