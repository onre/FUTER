#pragma once

#include <stdint.h>
#include <unistd.h>

/**
 * an attempt to keep track of what is what.
 *
 * FU_TYPED has a futype,
 * FU_IDENTIFIABLE has a futype and a futid,
 * FU_DRAWABALE is a widget really,
 *
 */
typedef enum futer_type {
    FUTYPE_NONE,
    FUTYPE_ARC,
    FUTYPE_BUTTON,
    FUTYPE_COLORMAP,
    FUTYPE_DRAWINFO,
    FUTYPE_EVENT,
    FUTYPE_HITBOX,
    FUTYPE_KEYMAP,
    FUTYPE_LABEL,
    FUTYPE_MENU,
    FUTYPE_MENUBAR,
    FUTYPE_MENUITEM,
    FUTYPE_OFFSET,
    FUTYPE_PALETTE,
    FUTYPE_POLYFILL,
    FUTYPE_POLYLINE,
    FUTYPE_POLYRECT,
    FUTYPE_POSITION,
    FUTYPE_PRIMITIVES,
    FUTYPE_SCREEN,
    FUTYPE_SEGMENT,
    FUTYPE_SIZE,
    FUTYPE_STATE,
    FUTYPE_STRING,
    FUTYPE_STYLE,
    FUTYPE_TEXT,
    FUTYPE_WIDGET_CONFIG,
    FUTYPE_WINDOW,
    FUTYPE_WINDOW_CONFIG,
} futer_type;

#define FUTYPE_STRINGS                                                 \
    {                                                                  \
        "None",         "Arc",      "Button",       "Colormap",        \
        "DrawInfo",     "Event",    "Hitbox",       "Keymap",          \
        "Label",        "Menu",     "Menubar",      "MenuItem",        \
        "Offset",       "Palette",  "Polyfill",     "Polyline",        \
        "Polyrect",     "Position", "Primitives",   "Screen",          \
        "Segment",      "Size",     "State",        "String",          \
        "Style",        "Text",     "WidgetConfig", "Window",          \
        "WindowConfig",                                                \
    }

#define FU_TYPED futer_type futype

typedef struct futyped {
    FU_TYPED;
} futyped;

typedef uint32_t futid_t;
typedef uint32_t xcb_gcontext_t;

#define FU_IDENTIFIABLE                                                \
    FU_TYPED;                                                          \
    futid_t futid

typedef struct futer_generic {
    FU_IDENTIFIABLE;
} futer_generic;

typedef struct futer_drawable futer_drawable;
typedef struct futer_drawinfo futer_drawinfo;
typedef struct futer_window futer_window;
typedef struct futer_state futer_state;
typedef struct futer_style futer_style;
typedef struct futer_size futer_size;
typedef struct futer_position futer_position;
typedef struct futer_point futer_point;
typedef struct futer_hitbox futer_hitbox;

typedef uint8_t futer_scale_factor;

#define FUTER_DRAWABLE_REFRESH_CALLBACK                                \
    void (*refresh)(futer_drawable *)

#define FU_DRAWABLE                                                    \
    FU_IDENTIFIABLE;                                                   \
    futer_state *state;                                                \
    futer_style *style;                                                \
    futer_size *size;                                                  \
    futer_position *position;                                          \
    futer_window *window;                                              \
    futer_drawinfo *_drawinfo;                                         \
    futer_scale_factor scale;                                          \
    xcb_gcontext_t pens[16];                                           \
    FUTER_DRAWABLE_REFRESH_CALLBACK;


typedef struct futer_drawable {
    FU_DRAWABLE;
} futer_drawable;

#define IS_FU_DRAWABLE(_p)                                             \
    ((_p)->futype == FUTYPE_LABEL || (_p)->futype == FUTYPE_BUTTON     \
     || (_p)->futype == FUTYPE_TEXT)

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
        if (_what->futype != _type)                                    \
            NOPE("wrong futype");                                      \
    } while (0)

/**
 * coordinates'n'stuff
 *
 * all primitives have a win and pen,
 * ones with points have the standard issue n/a,
 * rest are a mess
 */

#define FU_PRIMITIVE                                                   \
    FU_TYPED;                                                          \
    futer_window *win;                                                 \
    xcb_gcontext_t *pen

typedef struct futer_primitive {
    FU_PRIMITIVE;
} futer_primitive;

#define FU_POINTS                                                      \
    FU_PRIMITIVE;                                                      \
    futer_point **points;                                              \
    size_t npoints;                                                    \
    size_t apoints;


typedef struct futer_points_primitive {
    FU_POINTS;
} futer_points_primitive;

typedef struct futer_point {
    int16_t x;
    int16_t y;
} futer_point;

typedef struct futer_polyline {
    FU_POINTS;
} futer_polyline;

typedef struct futer_polyfill {
    FU_POINTS;
} futer_polyfill;

typedef struct futer_rect {
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
} futer_rect;

typedef struct futer_polyrect {
    FU_PRIMITIVE;
    futer_rect **rects;
    size_t nrects;
    size_t arects;
} futer_polyrect;

typedef struct futer_primitives {
    FU_TYPED;
    futer_primitive **primitives;
    size_t nprimitives;
    size_t aprimitives;
} futer_primitives;

typedef struct futer_string {
    FU_TYPED;
    char *bytes;
    size_t len;
} futer_string;

