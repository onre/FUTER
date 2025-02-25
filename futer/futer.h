#pragma once

#include <stdint.h>
#include <unicode/ustring.h>

#include <xcb/xcb.h>
#include <xcb/xproto.h>

#include "smallstamps.h"

#define FUTER_INITIAL_CHILDREN                  16
#define FUTER_INITIAL_WINDOWS                   8
#define FUTER_STRING_MAX                        1024

#define FUTER_LINE_THIN                         1
#define FUTER_LINE_MEDIUM                       2
#define FUTER_LINE_THICK                        4

#define D_FONT                                  "     abc123 "
#define D_FUTER                                 "  F U T E R "
#define D_X                                     "  [] X11 [] "
#define D_MISC                                  "        .oO "
#define D_PROF                                  "         <> "
#define D_WTF                                   "        o_0 "
#define D_PLZ                                   "        X_x "
#define D_WOW                                   "_o/ \\o/ \\o_ "
#define D_DRAW                                  "        ... "
#define D_HMM                                   "       .oO( "
#define D_ENDHMM                                " )\n"

#define FUTER_DEFAULT_STYLE_BUTTON_BORDER_WIDTH 8
#define FUTER_DEFAULT_STYLE_BORDER_WIDTH        1
#define FUTER_DEFAULT_STYLE_MARGIN              16
#define FUTER_DEFAULT_STYLE_PADDING             8

#define FUTER_EGA_BLACK                         0x0      /* 0x0 */
#define FUTER_EGA_BLUE                          0xaa     /* 0x1 */
#define FUTER_EGA_GREEN                         0xaa00   /* 0x2 */
#define FUTER_EGA_CYAN                          0xaaaa   /* 0x3 */
#define FUTER_EGA_RED                           0xaa0000 /* 0x4 */
#define FUTER_EGA_PURPLE                        0xaa00aa /* 0x5 */
#define FUTER_EGA_BROWN                         0xaa5500 /* 0x7 */
#define FUTER_EGA_LTGRAY                        0xaaaaaa /* 0x6 */
#define FUTER_EGA_GRAY                          0x555555 /* 0x8 */
#define FUTER_EGA_LTBLUE                        0x5555ff /* 0x9 */
#define FUTER_EGA_LTGREEN                       0x55ff55 /* 0xa */
#define FUTER_EGA_LTCYAN                        0x55ffff /* 0xb */
#define FUTER_EGA_PINK                          0xff5555 /* 0xc */
#define FUTER_EGA_MAGENTA                       0xff55ff /* 0xd */
#define FUTER_EGA_YELLOW                        0xffff55 /* 0xe */
#define FUTER_EGA_WHITE                         0xffffff /* 0xf */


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

/**
 * attempts at dimensions.
 */
typedef struct futer_size {
    FU_TYPED;
    uint16_t rel_width;
    uint16_t rel_height;
    uint16_t width;
    uint16_t height;
} futer_size;

typedef struct futer_offset {
    FU_TYPED;
    int16_t xoff;
    int16_t yoff;
} futer_offset;

typedef struct futer_position futer_position;

#define FUTER_INITIAL_DRAWABLES 16

typedef struct futer_drawinfo {
    FU_IDENTIFIABLE;
    futer_size *size;

    enum {
        FUTER_DRAWINFO_NO_FLAGS = 0,
        FUTER_DRAWINFO_CLEAR    = 1,
    } flags;

    futer_primitives *primitives;

    /**
     * the window fills in this one to properly offset whatever
     * this widget wants to draw.
     */
    futer_position *position;
} futer_drawinfo;

#define FUTER_PALETTE_COLOURS 16
#define FUTER_LINE_WEIGHTS    8

#define pen(colour, weight)   gc[(weight & 7) * 0x10 + (colour & 0xf)]

typedef struct futer_palette {
    FU_IDENTIFIABLE;
    enum colorname {
        FUTER_BLACK,
        FUTER_BLUE,
        FUTER_GREEN,
        FUTER_CYAN,
        FUTER_RED,
        FUTER_PURPLE,
        FUTER_BROWN,
        FUTER_LTGRAY,
        FUTER_GRAY,
        FUTER_LTBLUE,
        FUTER_LTGREEN,
        FUTER_LTCYAN,
        FUTER_PINK,
        FUTER_MAGENTA,
        FUTER_YELLOW,
        FUTER_WHITE,
    } colorname;
    uint32_t rgb[FUTER_PALETTE_COLOURS];
    xcb_gcontext_t gc[FUTER_PALETTE_COLOURS * FUTER_LINE_WEIGHTS];
    xcb_gcontext_t *bg;
    xcb_gcontext_t *fg;
    xcb_gcontext_t *ooh;
    xcb_gcontext_t *wow;
} futer_palette;

typedef struct futer_colormap {
    FU_IDENTIFIABLE;

    uint32_t bg;
    uint32_t fg;

    uint32_t ooh;
    uint32_t wow;

    uint32_t yay;
    uint32_t nay;
} futer_colormap;

typedef struct futer_keymap {
    FU_IDENTIFIABLE;

    uint16_t up;
    uint16_t down;
    uint16_t left;
    uint16_t right;
    uint16_t esc;
    uint16_t tab;
    uint16_t backspace;
    uint16_t enter;
} futer_keymap;

typedef struct futer_string {
    FU_TYPED;
    char *bytes;
    size_t len;
} futer_string;

typedef enum xorigin {
    FUTER_X_ORIGIN_LEFT,
    FUTER_X_ORIGIN_RIGHT,
    FUTER_X_ORIGIN_PARENT
} xorigin;

typedef enum yorigin {
    FUTER_Y_ORIGIN_TOP,
    FUTER_Y_ORIGIN_BOTTOM,
    FUTER_Y_ORIGIN_PARENT
} yorigin;

typedef enum hplace {
    FUTER_POS_H_ABS,
    FUTER_POS_H_LEFT,
    FUTER_POS_H_CENTER,
    FUTER_POS_H_RIGHT,
} hplace;

typedef enum vplace {
    FUTER_POS_V_ABS,
    FUTER_POS_V_TOP,
    FUTER_POS_V_CENTER,
    FUTER_POS_V_BOTTOM,
} vplace;

typedef enum align {
    FUTER_ALIGN_LEFT,
    FUTER_ALIGN_CENTER,
    FUTER_ALIGN_RIGHT,
} align;

typedef enum valign {
    FUTER_VALIGN_TOP,
    FUTER_VALIGN_CENTER,
    FUTER_VALIGN_BOTTOM,
} valign;

typedef struct futer_position {
    FU_TYPED;
    int16_t x;
    int16_t y;

    int16_t eff_x;
    int16_t eff_y;

    xorigin x_origin;
    yorigin y_origin;

    hplace horiz_placement;
    vplace vert_placement;
} futer_position;

typedef struct futer_state {
    FU_IDENTIFIABLE;
    enum {
        FUTER_S_NONE,
        FUTER_S_PRESSED,
        FUTER_S_HOVERED,
        FUTER_S_FOCUSED,
    } pointer;
    enum {
        FUTER_S_ALL_GOOD    = 0,
        FUTER_S_NEED_REDRAW = 1,
        FUTER_S_NEED_RECALC = (1 << 1),
    } draw;
    enum {
        FUTER_S_NOTHING,
        FUTER_S_EVENT_PENDING,
    } event;
    enum {
        FUTER_S_NO_NEWS,
        FUTER_S_SIZE_MISSING,
        FUTER_S_STYLE_MISSING,
        FUTER_S_POSITION_MISSING,
    } error;
    uint8_t enabled;
} futer_state;

typedef struct futer_style {
    FU_IDENTIFIABLE;
    uint8_t button_border_width;
    uint8_t border_width;
    uint8_t padding;
    uint8_t margin;
    futer_colormap *colormap;
} futer_style;

typedef enum futer_event_type {
    FUTER_E_BUTTON_PRESS    = 0,
    FUTER_E_BUTTON_RELEASE  = 1,
    FUTER_E_MENU_OPEN       = (1 << 1),
    FUTER_E_MENU_SELECT     = (1 << 2),
    FUTER_E_REDRAW_REQUEST  = (1 << 3),
    FUTER_E_REFRESH_REQUEST = (1 << 4),
    FUTER_E_CANCEL          = (1 << 5),
    FUTER_E_OK              = (1 << 6),
    FUTER_E_TAB             = (1 << 7),
    FUTER_E_BACKTAB         = (1 << 8),
    FUTER_E_FOCUS           = (1 << 9),
    FUTER_E_UNFOCUS         = (1 << 10),
    FUTER_E_HOVER           = (1 << 11),
    FUTER_E_UNHOVER         = (1 << 12),
} futer_event_type;


typedef struct futer_event {
    FU_TYPED;
    futer_event_type type;
    union {
        futer_position *pos;
    };
} futer_event;

typedef struct futer_hitbox {
    FU_IDENTIFIABLE;
    futer_drawable *owner;
    futer_size *size;
    futer_position *position;
    int16_t z;
} futer_hitbox;

/**
 * from here on, ID please.
 */

typedef struct futer_label {
    FU_DRAWABLE;
    futer_string *text;
    char *shortcut;
} futer_label;

typedef struct futer_text {
    FU_DRAWABLE;
    futer_string *string;
    futer_string **substrings;
    uint16_t nsubstrings;
    uint16_t asubstrings;

    char **lbreaks;
    uint16_t nlbreaks;
    uint16_t albreaks;

    align align;
    valign valign;
} futer_text;

typedef struct futer_button {
    FU_DRAWABLE;
    futer_label *label;
    void (*click)(futer_generic *, futer_event *e);
} futer_button;

typedef struct futer_menu {
    FU_DRAWABLE;
    futer_string *title;
    struct futer_menu_item **contents;
} futer_menu;

typedef struct futer_menu_bar {
    FU_DRAWABLE;
    futer_menu **menus;
} futer_menu_bar;

typedef struct futer_menu_item {
    FU_DRAWABLE;
    union {
        struct futer_menu submenu;
        futer_label *label;
    };
    void (*doit)(futer_generic *);
} futer_menu_item;

typedef struct futer_window_config {
    FU_TYPED;

    futer_string *title;
    futer_style *style;
    futer_position position;
    futer_size size;
} futer_window_config;

typedef struct futer_window futer_window;
typedef struct futer_screen {
    FU_TYPED;

    xcb_connection_t *xcb_conn;
    xcb_screen_t *xcb_screen;
    uint16_t width;
    uint16_t height;
    uint8_t root_depth;
    futer_window **windows;
    uint16_t nwindows;
    uint16_t awindows;
    futer_palette *palette;
    xcb_pixmap_t *stipple;

    futer_drawable *pressed;

} futer_screen;

extern futer_screen *fuscreen;

typedef struct futer_window {
    FU_IDENTIFIABLE;
    futer_window_config *config;
    uint16_t nchildren;
    uint16_t achildren;
    futer_drawable **children;

    futer_string *title;

    futer_size *size;
    futer_position *position;
    futer_style *style;

    futer_state *state;
    enum futer_window_state {
        FUTER_W_WITHOUT_FORM_AND_VOID = 0,
        FUTER_W_INITIALIZED           = 1,
        FUTER_W_XCB_CREATED           = (1 << 2),
        FUTER_W_MAPPED                = (1 << 3),
        FUTER_W_ICONIFIED             = (1 << 4),
    } wstate;
    enum futer_window_error {
        FUTER_W_ALL_GUCCI   = 0,
        FUTER_W_NEED_WIDTH  = 1,
        FUTER_W_NEED_HEIGHT = (1 << 2),
        FUTER_W_NEED_STYLE  = (1 << 3),
        FUTER_W_NEED_RECALC = (1 << 4),
    } error;
    void (*doit)(struct futer_window *);
    futer_screen *screen;
    futer_palette *palette;
    xcb_window_t win;
    futer_hitbox **hitboxes;
    size_t nhitboxes;
    size_t ahitboxes;
} futer_window;

typedef struct futer_widget_config {
    FU_TYPED;
    futer_style *style;
    futer_label *label;
    uint16_t tab_index;
} futer_widget_config;

/**
 * futer.c
 */

uint32_t futid_create(void);

void futer_panic(char *);
void futer_init(void);
/* sleep until something happens. */
void futer_yield(void);
void futer_deinit(void);

futer_screen *futer_get_screen(void);

futer_state *futer_state_new(void);
futer_point *futer_point_new(int16_t x, int16_t y);
futer_size *futer_size_new(uint16_t width, uint16_t height);
futer_offset *futer_offset_new(int16_t xoff, int16_t yoff);
futer_position *futer_position_new(int16_t x, int16_t y,
                                   xorigin x_origin, yorigin y_origin,
                                   hplace horiz_placement,
                                   vplace vert_placement);
futer_colormap *futer_get_default_colormap(void);
futer_style *futer_get_default_style(void);
futer_label *futer_get_default_label(void);

void futer_draw(futer_drawable **fdpp, size_t n);
/* make futer aware of the window */
void futer_add_window(futer_window *fwp);
void futer_drawable_check(futer_drawable *fdp);

void futer_recalc_all_windows(void);
void futer_draw_all_windows(void);
void futer_repaint_all_windows(void);
void futer_clear(futer_drawable *fdp, futer_window *fwp);
futer_palette *futer_palette_init(void);
void futer_palette_gc_init(futer_palette *palette, futer_window *fwp);
void futer_drawable_init(futer_drawable *fdp,
                         FUTER_DRAWABLE_REFRESH_CALLBACK);
void futer_drawable_set_position(futer_drawable *fdp,
                                 futer_position *fpp);
void futer_drawable_set_size(futer_drawable *fdp, futer_size *fpp);
futer_hitbox *futer_hitbox_new(futer_drawable *fdp, futer_size *fsp,
                               futer_position *fpp, int16_t z);
futer_event *futer_event_new(futer_event_type type);

futer_drawable *futer_get_pressed(void);
void futer_set_pressed(futer_drawable *fdp);
futer_drawable *futer_unset_pressed(void);

void futer_flush(void);
void futer_sync(void);

void futer_quit(int retval);

/**
 * error.c
 */
void futer_check_xcb_error(void);
void futer_handle_xcb_error(xcb_generic_error_t *error);

/**
 * button.c
 */
futer_button *futer_button_create(futer_widget_config *confp);
void futer_button_set_label(futer_button *fwp, futer_string *title);
void futer_button_refresh(futer_drawable *p);
void futer_button_set_position(futer_button *fbp, futer_position *fpp);
void futer_button_set_size(futer_button *fbp, futer_size *fsp);
void futer_button_recalc(futer_button *fbp);

/**
 * text.c 
 */
futer_text *futer_text_create(char *str);
void futer_text_set_string(futer_text *ftp, futer_string *fsp);
void futer_text_add_lbreak(futer_text *ftp, char *brk);
void futer_text_recalc(futer_text *ftp);
void futer_text_refresh(futer_drawable *p);
void futer_text_set_align(futer_text *ftp, align align);
void futer_text_set_valign(futer_text *ftp, valign valign);

/**
 * window.c
 */
futer_window *futer_window_create(futer_window_config *fwcp);
futer_window *futer_window_xcb_create(futer_window *fwp);
futer_window *futer_window_map(futer_window *fwp);
futer_window *futer_window_unmap(futer_window *fwp);
futer_window *futer_window_add_child(futer_window *fwp,
                                     futer_drawable *child);
void futer_window_add_hitbox(futer_window *fwp, futer_hitbox *fhbp);
futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title);
futer_window *futer_window_draw(futer_window *fwp);
futer_window *futer_window_recalc(futer_window *fwp);
int futer_window_has_hitbox(futer_window *fwp, futer_drawable *fdp);
void futer_window_process_event(futer_window *fwp, futer_event *fep);

/**
 * print.c
 */
void futer_print_futyped(futyped *fp);

/**
 * poly.c
 */
futer_polyline *futer_polyline_new(size_t npoints);
futer_polyfill *futer_polyfill_new(size_t npoints);
futer_polyrect *futer_polyrect_new(size_t nrects);
void futer_move_polylines(futer_polyline **plp, futer_offset *off);
void futer_polyline_add_point(futer_polyline *plp, int16_t x,
                              int16_t y);
void futer_polyfill_add_point(futer_polyfill *pfp, int16_t x,
                              int16_t y);
void futer_polylines_join(futer_polyline **dst, futer_polyline **src);

/**
 * string.c
 */
futer_string *futer_string_new(char *);
futer_string *futer_string_copy(futer_string *);
void futer_string_stroy(futer_string *);

/**
 * primitives.c
 */
futer_primitives *futer_primitives_new(size_t n);
void futer_primitives_add(futer_primitives *fprip, futer_primitive *fp);
void futer_primitives_clear(futer_primitives *fprip);
