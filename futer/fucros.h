#pragma once

#include "futypes.h"
#include "print.h"
#include "thread.h"

#define D_ANGSTA       "      d:(   "
#define D_BREAD        " _/\\_/\\_/\\_ "
#define D_DOPE         " ,--<LLLL-| "
#define D_DRAW         "     __/~__ "
#define D_ENDHMM       " )\n"
#define D_ERR          "        :'( "
#define D_EV           " -<>-<>-<>- "
#define D_FONT         "     ...xyz "
#define D_FUTER        "  F U T E R "
#define D_GANGSTA      "      d:)   "
#define D_GANGSTALOL   "      dxD   "
#define D_RIP          "         +- "
#define D_HAPPY        "        <|) "
#define D_MEM          "  010001011 "
#define D_HMM          "       .oO( "
#define D_HOORAY       "\\o/ \\ö/ \\o/ "
#define D_LOL          "       \":D\" "
#define D_MEGADOPE     " " D_BL "o" D_NO_BL "--<LLLL-| "
#define D_MEH          "_ö_ _o_ _o_ "
#define D_MISC         "        .oO "
#define D_PLZ          "        X_x "
#define D_PROF         "         <> "
#define D_THREAD       "  -=<X>=--=<"
#define D_WHEE         "\\o_ \\o/ _o/ "
#define D_WHY          "       ~><~ "
#define D_WOW          "_o/ \\o/ \\ö_ "
#define D_WTF          "        o_0 "
#define D_X            "         >< "
#define D_YAY          "\\o_ _o/ _ö/ "

#define D_PAD          "                  "

#define D_B            "\033[1m"
#define D_NO_B         "\033[22m"
#define D_I            "\033[3m"
#define D_NO_I         "\033[23m"
#define D_U            "\033[4m"
#define D_NO_U         "\033[24m"
#define D_BL           "\033[5m"
#define D_NO_BL        "\033[25m"
#define D_INV          "\033[7m"
#define D_NO_INV       "\033[27m"
#define D_NO           "\033[0m"

#define D_BLACK        "\033[0;30m"
#define D_GRAY         "\033[1;30m"
#define D_RED          "\033[0;31m"
#define D_PINK         "\033[1;31m"
#define D_GREEN        "\033[0;32m"
#define D_LTGREEN      "\033[1;32m"
#define D_ORANGE       "\033[0;33m"
#define D_YELLOW       "\033[1;33m"
#define D_BLUE         "\033[0;34m"
#define D_LTBLUE       "\033[1;34m"
#define D_MAGENTA      "\033[0;35m"
#define D_PURPLE       "\033[1;35m"
#define D_TURQUOISE    "\033[0;36m"
#define D_CYAN         "\033[1;36m"
#define D_LTGRAY       "\033[0;37m"
#define D_WHITE        "\033[1;37m"

#define D_BG_BLACK     "\033[0;40m"
#define D_BG_GRAY      "\033[1;40m"
#define D_BG_RED       "\033[0;41m"
#define D_BG_PINK      "\033[1;41m"
#define D_BG_GREEN     "\033[0;42m"
#define D_BG_LTGREEN   "\033[1;42m"
#define D_BG_ORANGE    "\033[0;43m"
#define D_BG_YELLOW    "\033[1;43m"
#define D_BG_BLUE      "\033[0;44m"
#define D_BG_LTBLUE    "\033[1;44m"
#define D_BG_MAGENTA   "\033[0;45m"
#define D_BG_PURPLE    "\033[1;45m"
#define D_BG_TURQUOISE "\033[0;46m"
#define D_BG_CYAN      "\033[1;46m"
#define D_BG_LTGRAY    "\033[0;47m"
#define D_BG_WHITE     "\033[1;47m"

#define D_NC           "\033[0;10m" /* "no colour" */


#define D_EVEN7RUNNER  "\033[1;36m" /* cyan */
#define D_XC8MASTER    "\033[1;35m" /* magenta */
#define D_1NTERVAL     "\033[0;33m" /* piss */
#define D_OTHER        "\033[1;31m" /* bright-ish red */
#define D_MA1N         "\033[1;42m"



/**
        size_t _tot = (size_t) nmemb * (size_t) size;                  \
        debugprintf(D_WTF "%s reallocated %ld %s\n", __FUNCTION__,         \
                (_tot & ~0x1FF) ? (_tot >> 10) : _tot,                 \
                (_tot & ~0x1FF) ? "kB" : "b");			       \
 */

#define reallocarray_and_check(to, nmemb, size)                        \
    do {                                                               \
        void *newp;                                                    \
        errno = 0;                                                     \
        newp  = reallocarray(to, (size_t) nmemb, (size_t) size);       \
        if (errno || !newp)                                            \
            NOPE("calloc(): can't allocate %ld * %ld bytes\n",         \
                 (size_t) nmemb, (size_t) size);                       \
        to = newp;                                                     \
    } while (0)

#define calloc_and_check(to, nmemb, size)                              \
    do {                                                               \
        to = calloc((size_t) nmemb, (size_t) size);                    \
        if (!to)                                                       \
            NOPE("calloc(): can't allocate %ld * %ld bytes\n",         \
                 (size_t) nmemb, (size_t) size);                       \
    } while (0)

#define malloc_and_check(to, size)                                     \
    do {                                                               \
        size_t s;                                                      \
        s  = size;                                                     \
        to = malloc(s);                                                \
        if (!to)                                                       \
            NOPE("malloc(): can't allocate %d bytes\n", s);            \
    } while (0)

#define NOPE(...)                                                      \
    do {                                                               \
        eprintf("\n--+-<NOPE! at %s:%d %s(): ", __FILE__, __LINE__,    \
                __FUNCTION__);                                         \
        eprintf(__VA_ARGS__);                                          \
        eprintf("\n\n");                                               \
        raise(SIGINT);                                                 \
        exit(-1);                                                      \
        __builtin_unreachable();                                       \
    } while (0)
