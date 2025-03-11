#pragma once

#include "fucros.h"

#define FUTER_DEBUG_ANNOUNCE_THREADS
#define FUTER_DEBUG_BACK_BUFFER_ALLOC
#define FUTER_DEBUG_BINDINGS
#undef FUTER_DEBUG_CALLED_HERE
#undef FUTER_DEBUG_DRAWING
#undef FUTER_DEBUG_EVENTS
#undef FUTER_DEBUG_EXTENTS
#define FUTER_DEBUG_KEYCODES
#undef FUTER_DEBUG_COPYAREA
#undef FUTER_DEBUG_LAYOUT
#define FUTER_DEBUG_PERFORMANCE
#undef FUTER_DEBUG_POSITION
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
#define FYI(__FYI__)
#endif



#define FUTER_IPSUM                                                    \
    "Lorem ipsum dolor sit amet, consectetur adipiscing elit,\nsed do eiusmod tempor incididunt ut labore et dolore\nmagna aliqua. Ut enim ad minim veniam, quis nostrud\nexercitation ullamco laboris nisi ut aliquip ex ea\ncommodo consequat. Duis aute irure dolor in reprehenderit\nin voluptate velit esse cillum dolore eu fugiat nulla\npariatur. Excepteur sint occaecat cupidatat non proident,\nsunt in culpa qui officia deserunt mollit anim id est laborum.\n"
