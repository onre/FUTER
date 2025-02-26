#pragma once

#include "futer.h"
#include "futypes.h"

extern futer_event **futer_event_q;

typedef enum {
    FUTER_EVSYS_NONE,
    FUTER_EVSYS_INITIALIZED,
    FUTER_EVSYS_READY,
    FUTER_EVSYS_FULL
} futer_event_state_t;

void futer_event_init(size_t qlen);
void futer_event_add(futer_event *e);
futer_event *futer_event_get(void);
void futer_events_process(void);
void futer_events_start(void);
void futer_events_stop(void);
