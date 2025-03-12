#pragma once

#include "futer.h"
#include "futypes.h"
#include "os.h"

#define FUPRINT_TERSE         1
#define FUPRINT_VERBOSE       2
#define FUPRINT_EXTRA_VERBOSE 3

char *futype_str(futyped *fp, int verbosity);

#define D_PRINT "        lp0: "

#ifdef DEBUG
void debugprintf_n(char *fmt, ...);
void debugprintf(char *fmt, ...);
#else
#define debugprintf(...)
#define debugprintf_n(...)
#endif /* DEBUG */

#define FUPR(_fp)     futype_str((futyped *) _fp, FUPRINT_TERSE)
#define FUPRINT(_fp)  futype_str((futyped *) _fp, FUPRINT_VERBOSE)
#define FUPRINTV(_fp) futype_str((futyped *) _fp, FUPRINT_EXTRA_VERBOSE)

#define FUPRI(_fp)                                                     \
    do {                                                               \
        char *__strp = futype_str((futyped *) _fp, FUPRINT_TERSE);     \
        fprintf(stderr, "%s", __strp);                                 \
        fflush(stderr);                                                \
        free(__strp);                                                  \
    } while (0)

#define FUPRINL(_fp)                                                   \
    do {                                                               \
        char *__strp = futype_str((futyped *) _fp, FUPRINT_TERSE);     \
        fprintf(stderr, "%s\n", __strp);                               \
        fflush(stderr);                                                \
        free(__strp);                                                  \
    } while (0)

#define FUWHERE(_fd)                                                   \
    do {                                                               \
        char *_fdstr;                                                  \
        FUCHECK_DRAWABLE(_fd);                                         \
        _fdstr = FUPRINT(_fd);                                         \
        debugprintf(D_X D_WHITE "FUWHERE()@%s:%d found %s" D_NO "\n",  \
                    __FILE__, __LINE__, _fdstr);                       \
        free(_fdstr);                                                  \
    } while (0)

#ifdef DEBUG

static inline void _wtf_drawable(futer_drawable_t *drawablep,
                                 const char *str) {
    char *fdpstr = FUPR(drawablep);
    debugprintf(D_PRINT "%s: %s\n", fdpstr, str);
    free(fdpstr);
}

#else /* !DEBUG */

#define _wtf_drawable(...)

#endif /* DEBUG */

#define eprintf(...)                                                   \
    do {                                                               \
        fprintf(stderr, __VA_ARGS__);                                  \
        fflush(stderr);                                                \
    } while (0)

#define errorprintf(fmt, ...)                                          \
    do {                                                               \
        char *fmtp = NULL;                                             \
        asprintf(&fmtp, D_RED "ERROR" D_NC ": %s", fmt);               \
        fprintf(stderr, fmtp, __VA_ARGS__);                            \
        free(fmtp);                                                    \
        fflush(stderr);                                                \
    } while (0)

#define wprintf(...) eprintf(__VA_ARGS__)
