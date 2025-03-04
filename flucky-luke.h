#pragma once

#include "os.h"
#include "macros.h"

#define SCOPE_MAX_OPTIONS 4

typedef struct scopeoption {
    char *acronym;
    char *description;
} scopeoption;

extern scopeoption scopeoptions[];
extern char *printbuf;
extern int printbuflen;

typedef struct devinfo {
    char *make;
    char *model;
    char *swvers;
    char *uhmvers;
    char *ufovers;
    scopeoption **options;
} devinfo;
