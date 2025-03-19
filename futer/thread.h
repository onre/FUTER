#pragma once

#include "futypes.h"
#include "os.h"

/**
 * thread.c
 */
void futer_thread_init(void);
void futer_thread_shutdown(void);
void futer_thread_create(
    futer_thread_type_enum type, void *owner, void *(*func)(void *),
    char *name
);
void futer_thread_runner_init(futer_thread_t *me);
void futer_thread_runner_init_done(futer_thread_t *me);

const char *futer_thread_debug_prefix_get(void);

futer_thread_t *futer_thread_get(pthread_t thread_id);
futer_thread_t *futer_systhread_get(futer_thread_type_enum which);
futer_thread_t *futer_thread_self(void);

futer_thread_t **futer_thread_me_ptr_get(void);
