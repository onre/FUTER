#pragma once

#include "futypes.h"
#include "fucros.h"

#define IS_A(_what, _type) (((futyped *) _what)->futype == _type)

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
        if (!IS_A(_what, _type))                                       \
            NOPE("wrong futype: %s", FUPRINT(_what));                  \
    } while (0)

#define FUCHECK_DRAWABLE(__p)                                          \
    do {                                                               \
        if (!__IS_FU_DRAWABLE((futyped *) __p))                        \
            NOPE("%s is not a drawable", FUPRINT(__p));                \
    } while (0)

inline static int __IS_FU_DRAWABLE(futyped *p) {
    const futer_type drawables[] = FUTYPE_DRAWABLES;
    const futer_type *ftp;

    if (!p)
        NOPE("expected a drawable fubject, got NULL");

    ftp = &drawables[0];

    while (ftp)
        if (*ftp == p->futype)
            return 1;
        else
            ftp++;

    return 0;
}

#define FUCHECK_PRIMITIVE(__p)                                         \
    do {                                                               \
        if (!__IS_FU_PRIMITIVE((futyped *) (__p)))                     \
            NOPE("%s is not a primitive", FUPRINT(__p));               \
    } while (0)

#define IS_FU_PRIMITIVE(__p) __IS_FU_PRIMITIVE((futyped *) __p)

inline static int __IS_FU_PRIMITIVE(futyped *p) {
    const futer_type primitives[] = FUTYPE_PRIMITIVES;
    const int nprimitives = sizeof primitives / sizeof(futer_type);

    if (!p)
        NOPE("expected a primitive fubject, got NULL");

    for (int i = 0; i < nprimitives; i++)
        if (primitives[i] == p->futype)
            return 1;

    return 0;
}

inline static uint8_t _bpp_t_to_depth(futer_bpp_t bpp) {
    if (bpp == FUTER_BPP_32)
        return 32;
    if (bpp == FUTER_BPP_24)
        return 24;
    if (bpp == FUTER_BPP_16)
        return 16;
    if (bpp == FUTER_BPP_15)
        return 15;
    if (bpp == FUTER_BPP_8)
        return 8;
    if (bpp == FUTER_BPP_4)
        return 4;
    return 1;
}

inline static futer_bpp_t _depth_to_bpp_t(uint8_t depth) {
    if (depth == 32)
        return FUTER_BPP_32;
    if (depth == 24)
        return FUTER_BPP_24;
    if (depth == 16)
        return FUTER_BPP_16;
    if (depth == 15)
        return FUTER_BPP_15;
    if (depth == 8)
        return FUTER_BPP_8;
    if (depth == 4)
        return FUTER_BPP_4;
    return FUTER_BPP_1;
}

#define _root_bpp_t                                                    \
    _depth_to_bpp_t(futer->screen->xcb_screen->root_depth)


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
