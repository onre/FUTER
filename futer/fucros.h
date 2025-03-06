#pragma once

#include "futypes.h"
#include "print.h"

#pragma once

#include <signal.h>

/**
        size_t _tot = (size_t) nmemb * (size_t) size;                  \
        dprintf(D_WTF "%s reallocated %ld %s\n", __FUNCTION__,         \
                (_tot & ~0x1FF) ? (_tot >> 10) : _tot,                 \
                (_tot & ~0x1FF) ? "kB" : "b");			       \
 */

#define reallocarray_and_check(to, nmemb, size)                        \
    do {                                                               \
        void *newp;                                                    \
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


#ifdef DEBUG
#ifndef DEBUGPRINTDEBUG
#define dprintf(...) eprintf(__VA_ARGS__)
#else
#define dprintf(...)                                                   \
    do {                                                               \
        eprintf("%s:%d:", __FILE__, __LINE__);                         \
        eprintf(__VA_ARGS__);                                          \
    } while (0)
#endif
#else
#define dprintf(...)
#endif

#define wprintf(...) eprintf(__VA_ARGS__)

#define NOPE(...)                                                      \
    do {                                                               \
        eprintf("\n--+-<NOPE! at %s:%d %s(): ", __FILE__, __LINE__,    \
                __FUNCTION__);                                         \
        eprintf(__VA_ARGS__);                                          \
        eprintf("\n\n");                                               \
        raise(SIGINT);                                                 \
        exit(-1);                                                      \
    } while (0)

#ifdef FUTER_DEBUG_CALLED_HERE
#define C()                                                            \
    do {                                                               \
        futer_millis _now = millis();                                  \
        dprintf("%-4ld,%03ld    " D_BL "called" D_NO_BL                \
                ": %s:%d %s()\n",                                      \
                _now / 1000, _now % 1000, __FILE__, __LINE__,          \
                __FUNCTION__);                                         \
    } while (0)

#define HERE()                                                         \
    do {                                                               \
        dprintf(D_BL " -=-HERE-=- " D_NO_BL " %s:%d %s()\n", __FILE__, \
                __LINE__, __FUNCTION__);                               \
    } while (0)
#else
#define C()
#define HERE()
#endif

#define FUCHECK_DRAWABLE(_p) (_IS_FU_DRAWABLE((futyped *) _p))

inline static void _IS_FU_DRAWABLE(futyped *p) {
    const futer_type drawables[] = FUTYPE_DRAWABLES;
    const futer_type *ftp;
    if (!p)
        NOPE("expected a drawable fubject, got NULL");

    ftp = &drawables[0];
    while (ftp)
        if (*ftp == p->futype)
            return;
        else
            ftp++;
    NOPE("not drawable: %s", FUPRINT(p));
}

#define FUCHECK_PRIMITIVE(_p) (_IS_FU_PRIMITIVE((futyped *) _p))

#define _IS_FU_PRIMITIVE(p)                                            \
    {                                                                  \
        const futer_type primitives[] = FUTYPE_PRIMITIVES;             \
        int found                     = 0;                             \
        futyped *pp                   = (futyped *) p;                 \
        const int nprimitives =                                        \
            sizeof primitives / sizeof(futer_type);                    \
        if (!pp)                                                       \
            NOPE("expected a primitive fubject, got NULL");            \
        for (int i = 0; i < nprimitives; i++)                          \
            if (primitives[i] == pp->futype)                           \
                found = 1;                                             \
        if (!found)                                                    \
            NOPE("not a primitive: %s", FUPRINT(p));                   \
    }

#define OF_FUTYPE(_me, _type)                                          \
    do {                                                               \
        _me->futype = _type;                                           \
    } while (0)

#define ONE_OF_FUTYPE(_me, _type)                                      \
    do {                                                               \
        _me->futid  = futid_create();                                  \
        _me->futype = _type;                                           \
    } while (0)

#define FUCHECK(_what, _type)                                          \
    do {                                                               \
        if (_what == NULL)                                             \
            NOPE("expected a fubject, got NULL");                      \
        if (((futyped *) _what)->futype != _type)                      \
            NOPE("wrong futype: %s", FUPRINT(_what));                  \
    } while (0)

#define _p_to_fdp                                                      \
    do {                                                               \
        FUCHECK_DRAWABLE(p);                                           \
        fdp = (futer_drawable *) p;                                    \
    } while (0)

#define _p_to_simpletextp                                              \
    do {                                                               \
        FUCHECK_DRAWABLE(p);                                           \
        simpletextp = (futer_drawable_simpletext_t *) p;               \
    } while (0)

#define _p_to_fbp                                                      \
    do {                                                               \
        FUCHECK(p, FUTYPE_BUTTON);                                     \
        fbp = (futer_button *) p;                                      \
    } while (0)

#define _p_to_ftp                                                      \
    do {                                                               \
        FUCHECK(p, FUTYPE_TEXT);                                       \
        ftp = (futer_text *) p;                                        \
    } while (0)

#define _p_to_fwp                                                      \
    do {                                                               \
        FUCHECK(p, FUTYPE_WINDOW);                                     \
        fwp = (futer_window *) p;                                      \
    } while (0)

#define _p_to_fcp                                                      \
    do {                                                               \
        FUCHECK(p, FUTYPE_CANVAS);                                     \
        fcp = (futer_canvas *) p;                                      \
    } while (0)

#define _p_to_canvasp                                                  \
    do {                                                               \
        FUCHECK(p, FUTYPE_CANVAS);                                     \
        canvasp = (futer_canvas *) p;                                  \
    } while (0)

#define _p_to_gridp                                                    \
    do {                                                               \
        FUCHECK(p, FUTYPE_GRID);                                       \
        gridp = (futer_grid *) p;                                      \
    } while (0)

#define _p_to_drawstuffp                                               \
    do {                                                               \
        FUCHECK(p, FUTYPE_DRAWSTUFF);                                  \
        drawstuffp = (futer_drawstuff *) p;                            \
    } while (0)

#define _p_to_colorpickerp                                             \
    do {                                                               \
        FUCHECK(p, FUTYPE_COLORPICKER);                                \
        colorpickerp = (futer_colorpicker *) p;                        \
    } while (0)
