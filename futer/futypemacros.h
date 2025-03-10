#pragma once

#include "futypes.h"
#include "fucros.h"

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
        fdp = (futer_drawable_t *) p;                                  \
    } while (0)

#define _p_to_drawablep                                                \
    do {                                                               \
        FUCHECK_DRAWABLE(p);                                           \
        drawablep = (futer_drawable_t *) p;                            \
    } while (0)

#define _p_to_surfacep                                                 \
    do {                                                               \
        FUCHECK_DRAWABLE(p);                                           \
        surfacep = (futer_surface_t *) p;                              \
    } while (0)

#define _p_to_subp                                                     \
    do {                                                               \
        FUCHECK_DRAWABLE(p);                                           \
        subp = (futer_drawable_t *) p;                                 \
    } while (0)

#define _s_to_subp                                                     \
    do {                                                               \
        FUCHECK_DRAWABLE(s);                                           \
        subp = (futer_drawable_t *) s;                                 \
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

#define _p_to_windowp                                                  \
    do {                                                               \
        FUCHECK(p, FUTYPE_WINDOW);                                     \
        windowp = (futer_window *) p;                                  \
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
