#pragma once

#include "futer.h"
#include "futypes.h"

#define FUPRINT_TERSE         1
#define FUPRINT_VERBOSE       2
#define FUPRINT_EXTRA_VERBOSE 3

#define FUPR(_fp)             futype_str((futyped *) _fp, FUPRINT_TERSE)
#define FUPRINT(_fp)          futype_str((futyped *) _fp, FUPRINT_VERBOSE)
#define FUPRINTV(_fp)         futype_str((futyped *) _fp, FUPRINT_EXTRA_VERBOSE)

#define FUWHERE(_fd)                                                   \
    do {                                                               \
        char *_fdstr;                                                  \
        FUCHECK_DRAWABLE(_fd);                                         \
        _fdstr = FUPRINT(_fd);                                         \
        dprintf(D_X D_WHITE "FUWHERE()@%s:%d found %s" D_NO "\n",      \
                __FILE__, __LINE__, _fdstr);                           \
        free(_fdstr);                                                  \
    } while (0)

char *futype_str(futyped *fp, int verbosity);
