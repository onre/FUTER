#pragma once

#include <stdint.h>
#include <unicode/ustring.h>

#include <xcb/xcb.h>

#define FUTER_INITIAL_CHILDREN 16
#define FUTER_STRING_MAX       1024

#define FUTER_LINE_THIN        1
#define FUTER_LINE_MEDIUM      2
#define FUTER_LINE_THICK       4

#define DP_PREFIX              "%%0 FUTER: "

/**
 * coordinates, X11 compatible.
 */
typedef struct futer_point {
    int16_t x;
    int16_t y;
} futer_point;

typedef struct futer_polyline {
    futer_point **points;
    int npoints;
    int apoints;
    xcb_gcontext_t pen;
} futer_polyline;

/**
 * attempts at dimensions.
 */
typedef struct futer_size {
    uint16_t rel_width;
    uint16_t rel_height;
    uint16_t width;
    uint16_t height;
} futer_size;

typedef struct futer_drawinfo {
    futer_size *size;
    /* repeat for every drawable item type */
    futer_polyline **polylines;
} futer_drawinfo;

/**
 * an attempt to know what is what.
 */
typedef enum futer_type {
    FUTYPE_NONE,
    FUTYPE_STRING,
    FUTYPE_WINDOW,
    FUTYPE_LABEL,
    FUTYPE_BUTTON,
    FUTYPE_STATE,
} futer_type;

#define IDENTIFIABLE                                                   \
    uint32_t futid;                                                    \
    futer_type futype;

typedef struct futer_generic {
    IDENTIFIABLE;
} futer_generic;

#define DRAWABLE                                                       \
    IDENTIFIABLE futer_drawinfo *(*get_drawinfo)(                      \
        struct futer_drawable *);

typedef struct futer_drawable {
    DRAWABLE;
} futer_drawable;

#define IS_DRAWABLE(_p)                                                \
    ((_p)->futype == FUTYPE_LABEL || (_p)->futype == FUTYPE_BUTTON)

#define OF_FUTYPE(_me, _type)                                          \
    do {                                                               \
        _me->futid  = futid_create();                                  \
        _me->futype = _type;                                           \
    } while (0)

/**
 * these do not need an ID.
 */
typedef struct futer_colormap {
    uint32_t bg;
    uint32_t fg;

    uint32_t ooh;
    uint32_t wow;

    uint32_t yay;
    uint32_t nay;
} futer_colormap;

typedef struct futer_keymap {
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
    IDENTIFIABLE;
    char *bytes;
    size_t len;
} futer_string;

typedef struct futer_position {
    int16_t rel_x;
    int16_t rel_y;
    uint16_t x;
    uint16_t y;
} futer_position;

typedef struct futer_state {
    IDENTIFIABLE;
    enum {
        FUTER_S_NONE,
        FUTER_S_DISABLED,
        FUTER_S_PRESSED,
        FUTER_S_HOVERED,
    } pointer;
    enum {
        FUTER_S_ALL_GOOD,
        FUTER_S_NEED_REDRAW,
        FUTER_S_NEED_RECONF,
    } draw;
    enum {
        FUTER_S_NO_NEWS,
        FUTER_S_EVENT_PENDING,
    } event;
} futer_state;

typedef struct futer_style {
    uint8_t border_width;
    uint8_t padding;
    uint8_t margin;
    futer_colormap *colormap;
} futer_style;

typedef struct futer_event {
    enum {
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

    } type;
} futer_event;

/**
 * from here on, ID please.
 */

typedef struct futer_label {
    DRAWABLE;
    futer_string *text;
    futer_state *state;
    char *shortcut;
} futer_label;

typedef struct futer_button {
    DRAWABLE;
    futer_position *position;
    futer_label *label;
    futer_state *state;
    void (*doit)(futer_generic *);
} futer_button;

typedef struct futer_menu {
    DRAWABLE;
    futer_string *title;
    futer_state *state;
    struct futer_menu_item **contents;
} futer_menu;

typedef struct futer_menu_bar {
    DRAWABLE;
    futer_menu **menus;
    futer_state *state;
} futer_menu_bar;

typedef struct futer_menu_item {
    DRAWABLE;
    union {
        struct futer_menu submenu;
        futer_label *label;
    };
    futer_state *state;
    void (*doit)(futer_generic *);
} futer_menu_item;

typedef struct futer_window_config {
    futer_string *title;
    futer_style *style;
    futer_position position;
    futer_size size;
} futer_window_config;

typedef struct futer_screen {
    xcb_connection_t *xcb_conn;
    xcb_screen_t *xcb_screen;
    uint16_t width;
    uint16_t height;

    uint8_t root_depth;
} futer_screen;

typedef struct futer_window {
    IDENTIFIABLE;
    futer_window_config *config;
    uint16_t nchildren;
    uint16_t achildren;
    futer_generic **children;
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
    } error;
    void (*doit)(struct futer_window *);
    futer_screen *screen;
    xcb_window_t win;
    xcb_gcontext_t *bg;
    xcb_gcontext_t *fg;
    xcb_gcontext_t *ooh;
    xcb_gcontext_t *wow;
    xcb_gcontext_t *yay;
    xcb_gcontext_t *nay;
} futer_window;

typedef struct futer_widget_config {
    futer_style *style;
    futer_label *label;
    uint16_t tab_index;
} futer_widget_config;

uint32_t futid_create(void);

futer_window *futer_window_create(futer_window_config *fwcp);
futer_window *futer_window_xcb_create(futer_window *fwp);
futer_window *futer_window_map(futer_window *fwp);
futer_window *futer_window_unmap(futer_window *fwp);
futer_window *futer_window_add_child(futer_window *fwp,
                                     futer_generic *child);
futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title);

void futer_panic(char *);
void futer_init(void);
void futer_deinit(void);
void futer_yield(void (*callback)(void));
void futer_check_xcb_error(void);
void futer_handle_xcb_error(xcb_generic_error_t *error);
futer_screen *futer_get_screen(void);

futer_string *futer_string_new(char *);
futer_state *futer_state_new(void);
futer_point *futer_point_new(int16_t x, int16_t y);
futer_size *futer_size_new(uint16_t width, uint16_t height);
futer_polyline *futer_polyline_new(int npoints);

futer_colormap *futer_get_default_colormap(void);
futer_style *futer_get_default_style(void);
futer_label *futer_get_default_label(void);

futer_button *futer_button_create(futer_widget_config *confp);
futer_button *futer_button_set_label(futer_button *fwp,
                                     futer_string *title);
futer_drawinfo *futer_button_get_drawinfo(futer_drawable *p);

void futer_draw(futer_window *win, futer_drawinfo **dip);
