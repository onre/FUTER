#pragma once

#include "os.h"

#define reallocarray_and_check(to, nmemb, size)                        \
    do {                                                               \
        void *newp;                                                    \
        dprintf(D_WTF "realloc %p: %ld * %ld\n", to, (size_t) nmemb,   \
                (size_t) size);                                        \
        errno = 0;                                                     \
        newp  = reallocarray(to, (size_t) nmemb, (size_t) size);       \
        if (errno || !newp) {                                          \
            NOPE("calloc(): can't allocate %ld * %ld bytes\n",         \
                 (size_t) nmemb, (size_t) size);                       \
            exit(-1);                                                  \
        }                                                              \
        to = newp;                                                     \
    } while (0)

#define calloc_and_check(to, nmemb, size)                              \
    do {                                                               \
        to = calloc((size_t) nmemb, (size_t) size);                    \
        if (!to) {                                                     \
            NOPE("calloc(): can't allocate %ld * %ld bytes\n",         \
                 (size_t) nmemb, (size_t) size);                       \
            exit(-1);                                                  \
        }                                                              \
    } while (0)

#define malloc_and_check(to, size)                                     \
    do {                                                               \
        size_t s;                                                      \
        s  = size;                                                     \
        to = malloc(s);                                                \
        if (!to) {                                                     \
            NOPE("malloc(): can't allocate %d bytes\n", s);            \
            exit(-1);                                                  \
        }                                                              \
    } while (0)

#define eprintf(...)                                                   \
    do {                                                               \
        fprintf(stderr, __VA_ARGS__);                                  \
        fflush(stderr);                                                \
    } while (0)

#ifdef NODEBUG
#define dprintf(...)
#else
#define dprintf(...) eprintf(__VA_ARGS__)
#endif

#define wprintf(...) eprintf(__VA_ARGS__)

#define NOPE(...)                                                      \
    do {                                                               \
        eprintf("\n***  NOPE! at %s:%d %s(): ", __FILE__, __LINE__,    \
                __FUNCTION__);                                         \
        eprintf(__VA_ARGS__);                                          \
        eprintf("\n\n");                                               \
        exit(-1);                                                      \
    } while (0)

#define C()                                                            \
    do {                                                               \
        dprintf("*** CALLED: %s:%d %s()\n", __FILE__, __LINE__,        \
                __FUNCTION__);                                         \
    } while (0)

#define HERE()                                                         \
    do {                                                               \
        dprintf("***   HERE: %s:%d %s()\n", __FILE__, __LINE__,        \
                __FUNCTION__);                                         \
    } while (0)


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
