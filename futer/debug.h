#pragma once

#include "fucros.h"

#define FUTER_DEBUG_ANNOUNCE_THREADS
#define FUTER_DEBUG_BACK_BUFFER_ALLOC
#define FUTER_DEBUG_BINDINGS
#define FUTER_DEBUG_CALLED_HERE
#define FUTER_DEBUG_DRAWING
#undef FUTER_DEBUG_EVENTS
#undef FUTER_DEBUG_EXTENTS
#define FUTER_DEBUG_KEYCODES
#define FUTER_DEBUG_COPYAREA
#undef FUTER_DEBUG_LAYOUT
#define FUTER_DEBUG_PERFORMANCE
#define FUTER_DEBUG_POSITION
#undef FUTER_DEBUG_PRINT_EVENTS
#define FUTER_DEBUG_REACTIONS
#undef FUTER_DEBUG_BOUNDING_BOX

#undef FUTER_DEBUG_FLUSH_IS_SYNC
#undef FUTER_DEBUG_SIGINT_ON_X11_ERRORS

#undef FUTER_DEBUG_MADNESS

#ifdef FUTER_DEBUG_CALLED_HERE
#define C()                                                            \
    do {                                                               \
        debugprintf(D_PURPLE " <>called<> " D_NC ": %s:%d %s()\n",     \
                    __FILE__, __LINE__, __FUNCTION__);                 \
    } while (0)

#define HERE()                                                         \
    do {                                                               \
        debugprintf(D_PINK " >-=HERE=-< " D_NC " %s:%d %s()\n",        \
                    __FILE__, __LINE__, __FUNCTION__);                 \
    } while (0)
#define FYI(__FYI__)                                                   \
    do {                                                               \
        debugprintf(D_LTBLUE "~=- fyi -=~ " D_NC " %s:%d %s(): %s\n",  \
                    __FILE__, __LINE__, __FUNCTION__, __FYI__);        \
    } while (0)
#else
#define C()
#define HERE()
#define FYI()
#endif
