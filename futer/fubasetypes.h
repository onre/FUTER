#pragma once

#include "fuint.h"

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
    FUTYPE_CANVAS,
    FUTYPE_CHOICE,
    FUTYPE_CHOICES,
    FUTYPE_COLORPICKER,
    FUTYPE_COLORSCHEME,
    FUTYPE_COPYAREA,
    FUTYPE_DRAWINFO,
    FUTYPE_DRAWSTUFF,
    FUTYPE_EVENT,
    FUTYPE_EXTENTS,
    FUTYPE_FUTER,
    FUTYPE_PROG,
    FUTYPE_GFXBUF,
    FUTYPE_GRID,
    FUTYPE_HITBOX,
    FUTYPE_IVACTION,
    FUTYPE_KEYMAP,
    FUTYPE_LABEL,
    FUTYPE_MENU,
    FUTYPE_MENUBAR,
    FUTYPE_MENUITEM,
    FUTYPE_OFFSET,
    FUTYPE_PALETTE,
    FUTYPE_PALETTE_ENTRY,
    FUTYPE_PLACEMENT,
    FUTYPE_POLYFILL,
    FUTYPE_POLYLINE,
    FUTYPE_POLYRECT,
    FUTYPE_POLYSEGMENT,
    FUTYPE_POSITION,
    FUTYPE_PRIMITIVELIST,
    FUTYPE_SCREEN,
    FUTYPE_SEGMENT,
    FUTYPE_SIMPLETEXT,
    FUTYPE_SIZE,
    FUTYPE_STATE,
    FUTYPE_STRING,
    FUTYPE_STYLE,
    FUTYPE_TRANSMOGRIFIER_CHAIN,
    FUTYPE_TRANSMOGRIFIER_ARGS,
    FUTYPE_TEXT,
    FUTYPE_THREAD,
    FUTYPE_WIDGET_CONFIG,
    FUTYPE_WINDOW,
} futer_type;

typedef enum futer_event_type {
    FUTER_E_BUTTON_PRESS,
    FUTER_E_BUTTON_RELEASE,
    FUTER_E_MENU_OPEN,
    FUTER_E_MENU_SELECT,
    /* these need to go */
    FUTER_E_REDRAW_REQUEST,
    FUTER_E_REFRESH_REQUEST,
    /* this one replaces them, it... provokes a reaction. */
    FUTER_E_PROVOCATION,
    FUTER_E_CANCEL,
    FUTER_E_OK,
    FUTER_E_TAB,
    FUTER_E_BACKTAB,
    FUTER_E_FOCUS,
    FUTER_E_UNFOCUS,
    FUTER_E_HOVER,
    FUTER_E_UNHOVER,
    FUTER_E_MAPPED,
    FUTER_E_UNMAPPED,
    FUTER_E_EXPOSED,
    FUTER_E_RESIZED,
    FUTER_E_KEYDOWN,
    FUTER_E_KEYUP,
    FUTER_E_STATE_CHANGE,
} futer_event_type;

#ifdef _FUTER_FUTYPE_MAPS

typedef struct futer_event_str_t {
    const futer_event_type type;
    const char *desc;
} futer_event_str_t;

typedef struct futer_type_str_t {
    const futer_type type;
    const char *desc;
} futer_type_str_t;

static const futer_event_str_t futer_event_str_map[] = {
    {FUTER_E_BACKTAB, "BackTab"},
    {FUTER_E_BUTTON_PRESS, "ButtonPress"},
    {FUTER_E_BUTTON_RELEASE, "ButtonRelease"},
    {FUTER_E_CANCEL, "Cancel"},
    {FUTER_E_EXPOSED, "Exposed"},
    {FUTER_E_FOCUS, "Focus"},
    {FUTER_E_HOVER, "Hover"},
    {FUTER_E_KEYDOWN, "KeyDown"},
    {FUTER_E_KEYUP, "KeyDown"},
    {FUTER_E_KEYUP, "StateChange"},
    {FUTER_E_MAPPED, "Mapped"},
    {FUTER_E_MENU_OPEN, "MenuOpen"},
    {FUTER_E_MENU_SELECT, "MenuSelect"},
    {FUTER_E_OK, "OK"},
    {FUTER_E_PROVOCATION, "Provocation"},
    {FUTER_E_REDRAW_REQUEST, "RedrawRequest"},
    {FUTER_E_REFRESH_REQUEST, "RefreshRequest"},
    {FUTER_E_RESIZED, "Resized"},
    {FUTER_E_TAB, "Tab"},
    {FUTER_E_UNFOCUS, "Unfocus"},
    {FUTER_E_UNHOVER, "Unhover"},
    {FUTER_E_UNMAPPED, "Unmapped"},
};

static const int futer_event_str_count =
    sizeof(futer_event_str_map) / sizeof(futer_event_str_t);

#define LAST_FUTER_EVENT_TYPE FUTER_E_RESIZED

static const futer_type_str_t futer_type_str_map[] = {
    {FUTYPE_NONE, "None"},
    {FUTYPE_ARC, "Arc"},
    {FUTYPE_BUTTON, "Button"},
    {FUTYPE_CANVAS, "Canvas"},
    {FUTYPE_CHOICE, "Choice"},
    {FUTYPE_CHOICES, "Choices"},
    {FUTYPE_COLORPICKER, "ColorPicker"},
    {FUTYPE_COLORSCHEME, "ColorScheme"},
    {FUTYPE_COPYAREA, "CopyArea"},
    {FUTYPE_DRAWINFO, "DrawInfo"},
    {FUTYPE_DRAWSTUFF, "DrawStuff"},
    {FUTYPE_EVENT, "Event"},
    {FUTYPE_EXTENTS, "Extents"},
    {FUTYPE_FUTER, "FUTER"},
    {FUTYPE_PROG, "Program"},
    {FUTYPE_GFXBUF, "GfxBuffer"},
    {FUTYPE_GRID, "Grid"},
    {FUTYPE_HITBOX, "Hitbox"},
    {FUTYPE_IVACTION, "1ntervalAction"},
    {FUTYPE_KEYMAP, "Keymap"},
    {FUTYPE_LABEL, "Label"},
    {FUTYPE_MENU, "Menu"},
    {FUTYPE_MENUBAR, "Menubar"},
    {FUTYPE_MENUITEM, "Menuitem"},
    {FUTYPE_OFFSET, "Offset"},
    {FUTYPE_PALETTE, "Palette"},
    {FUTYPE_PALETTE_ENTRY, "PaletteEntry"},
    {FUTYPE_PLACEMENT, "Placement"},
    {FUTYPE_POLYFILL, "Polyfill"},
    {FUTYPE_POLYLINE, "Polyline"},
    {FUTYPE_POLYRECT, "Polyrectp"},
    {FUTYPE_POLYSEGMENT, "Polysegment"},
    {FUTYPE_POSITION, "Position"},
    {FUTYPE_PRIMITIVELIST, "PrimitiveList"},
    {FUTYPE_SCREEN, "Screen"},
    {FUTYPE_SEGMENT, "Segment"},
    {FUTYPE_SIMPLETEXT, "SimpleText"},
    {FUTYPE_SIZE, "Size"},
    {FUTYPE_STATE, "State"},
    {FUTYPE_STRING, "String"},
    {FUTYPE_STYLE, "Style"},
    {FUTYPE_TRANSMOGRIFIER_CHAIN, "XmogrifierChain"},
    {FUTYPE_TRANSMOGRIFIER_ARGS, "XmogrifierArgs"},
    {FUTYPE_TEXT, "Text"},
    {FUTYPE_THREAD, "Thread"},
    {FUTYPE_WIDGET_CONFIG, "WidgetConfig"},
    {FUTYPE_WINDOW, "Window"},
};

static const int futer_type_str_count =
    sizeof(futer_type_str_map) / sizeof(futer_type_str_t);

#define LAST_FUTYPE FUTYPE_WINDOW

#endif /* _FUTER_FUTYPE_MAPS */



#define FUTYPE_PRIMITIVES \
    {FUTYPE_COPYAREA,     \
     FUTYPE_POLYFILL,     \
     FUTYPE_POLYLINE,     \
     FUTYPE_POLYRECT,     \
     FUTYPE_POLYSEGMENT,  \
     FUTYPE_SEGMENT,      \
     FUTYPE_ARC,          \
     FUTYPE_NONE}

#define FUTYPE_DRAWABLES    \
    {                       \
        FUTYPE_BUTTON,      \
        FUTYPE_CANVAS,      \
        FUTYPE_COLORPICKER, \
        FUTYPE_DRAWSTUFF,   \
        FUTYPE_GRID,        \
        FUTYPE_LABEL,       \
        FUTYPE_MENU,        \
        FUTYPE_MENUBAR,     \
        FUTYPE_MENUITEM,    \
        FUTYPE_SIMPLETEXT,  \
        FUTYPE_TEXT,        \
        FUTYPE_WINDOW,      \
        FUTYPE_NONE,        \
    }

#define FUTYPE_SURFACES \
    {                   \
        FUTYPE_WINDOW,  \
        FUTYPE_CANVAS,  \
    }

#define FU_TYPED futer_type futype

typedef struct futyped {
    FU_TYPED;
} futyped;

#define FU_IDENTIFIABLE \
    FU_TYPED;           \
    futid_t futid

typedef struct futer_generic {
    FU_IDENTIFIABLE;
} futer_generic_t;
