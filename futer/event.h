#pragma once

#include "futer.h"
#include "futypes.h"

futer_event_t *futer_event_new(futer_event_type type);
futer_event_t *futer_event_copy(futer_event_t *srceventp);
void futer_event_init(size_t qlen);
void futer_event_add(futer_event_t *e, void *origin);
futer_event_t *futer_event_get(void);
void futer_events_start(void);
void futer_events_stop(void);
void futer_event_destroy(futer_event_t *fep);

int futer_event_process(void);
void futer_event_thread_init(void);
void *futer_event_thread_run(void *arg);
int futer_event_thread_iterate(void);
void futer_event_thread_wakeup_handler(int signum);
