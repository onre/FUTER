#pragma once

#include "fucros.h"

#define FUTER_DEBUG_LAYOUT
#define FUTER_DEBUG_EVENTS
#define FUTER_DEBUG_PRINT_EVENTS
#define FUTER_DEBUG_EXTENTS
#define FUTER_DEBUG_PERFORMANCE
#define FUTER_DEBUG_BACK_BUFFER_ALLOC
#define FUTER_DEBUG_BINDINGS
#define FUTER_DEBUG_DRAWING
#define FUTER_DEBUG_ANNOUNCE_THREADS
#define FUTER_DEBUG_KEYCODES
#define FUTER_DEBUG_CALLED_HERE
#undef DEBUG_BOUNDING_BOX


#undef FUTER_DEBUG_MADNESS

static inline void _wtf_drawable(futer_drawable_t *drawablep,
                                 const char *str) {
    char *fdpstr = FUPR(drawablep);
    dprintf(D_WTF "%s: %s\n", fdpstr, str);
    free(fdpstr);
}
