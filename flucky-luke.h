#pragma once

#define malloc_and_check(to, size)                                     \
    do {                                                               \
        to = malloc(size);                                             \
        if (!to) {                                                     \
            eprintf("out of memory?\n");                               \
            exit(-1);                                                  \
        }                                                              \
    } while (0)

#define eprintf(...)                                                   \
    do {                                                               \
        fprintf(stderr, __VA_ARGS__);                                  \
        fflush(stderr);                                                \
    } while (0)

#define dprintf(...)      eprintf(__VA_ARGS__)
#define wprintf(...)      eprintf(__VA_ARGS__)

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
