#pragma once

/**
 * these only affect how spammy the program is.
 */
#define FUTER_DEBUG_ANNOUNCE_THREADS
#undef FUTER_DEBUG_BACK_BUFFER_ALLOC
#undef FUTER_DEBUG_BINDINGS
#undef FUTER_DEBUG_BOUNDING_BOX
#undef FUTER_DEBUG_CALLED_HERE
#undef FUTER_DEBUG_CLEAR
#undef FUTER_DEBUG_COPYAREA
#define FUTER_DEBUG_DRAWING
#define FUTER_DEBUG_EMS
#define FUTER_DEBUG_EVENTS
#undef FUTER_DEBUG_EXTENTS
#define FUTER_DEBUG_INTERVAL_ACTIONS
#undef FUTER_DEBUG_KEYCODES
#define FUTER_DEBUG_LAYOUT
#undef FUTER_DEBUG_PERFORMANCE
#undef FUTER_DEBUG_POSITION
#define FUTER_DEBUG_PRINT_EVENTS
#define FUTER_DEBUG_PRINT_XCB_EVENTS
#undef FUTER_DEBUG_REACTIONS
#define FUTER_DEBUG_RENDER_TEXT
#undef FUTER_DEBUG_XMOG

/**
 * these change the way the program works.
 */
#undef FUTER_DEBUG_FLUSH_IS_SYNC
#undef FUTER_DEBUG_SIGINT_ON_X11_ERRORS
#undef FUTER_DEBUG_CHECK_EVERY_DRAW_OP

/**
 * just don't.
 */
#undef FUTER_DEBUG_MADNESS

#ifdef FUTER_DEBUG_CALLED_HERE
#define C()                                                \
    do {                                                   \
        debugprintf(                                       \
            D_PURPLE " <>called<> " D_NC ": %s:%d %s()\n", \
            __FILE__,                                      \
            __LINE__,                                      \
            __FUNCTION__                                   \
        );                                                 \
    } while (0)

#define HERE()                                          \
    do {                                                \
        debugprintf(                                    \
            D_PINK " >-=HERE=-< " D_NC " %s:%d %s()\n", \
            __FILE__,                                   \
            __LINE__,                                   \
            __FUNCTION__                                \
        );                                              \
    } while (0)
#define FYI(__FYI__)                                          \
    do {                                                      \
        debugprintf(                                          \
            D_LTBLUE "~=- fyi -=~ " D_NC " %s:%d %s(): %s\n", \
            __FILE__,                                         \
            __LINE__,                                         \
            __FUNCTION__,                                     \
            __FYI__                                           \
        );                                                    \
    } while (0)
#else
#define C()
#define HERE()
#define FYI(__FYI__)
#endif



#define FUTER_IPSUM \
    "Lorem ipsum dolor sit amet, consectetur adipiscing elit,\nsed do eiusmod tempor incididunt ut labore et dolore\nmagna aliqua. Ut enim ad minim veniam, quis nostrud\nexercitation ullamco laboris nisi ut aliquip ex ea\ncommodo consequat. Duis aute irure dolor in reprehenderit\nin voluptate velit esse cillum dolore eu fugiat nulla\npariatur. Excepteur sint occaecat cupidatat non proident,\nsunt in culpa qui officia deserunt mollit anim id est laborum.\n"
