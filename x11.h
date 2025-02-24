#pragma once

#include "flucky-luke.h"

#include "scaler.h"

#define XW_STATE_INITIALIZED 1
#define XW_STATE_REDRAW      (1 << 1)
#define XW_STATE_RECONF      (1 << 2)
#define XW_STATE_QUIT        (1 << 15)

typedef struct x11winpath {
    path *path;
    uint8_t style;
    int16_t xoff;
    int16_t yoff;
} x11winpath;

typedef struct x11win {
    xcb_connection_t *conn;
    xcb_screen_t *screen;
    xcb_window_t win;

    scaler_state *scaler;

    uint16_t initial_width;
    uint16_t initial_height;
    uint16_t width;
    uint16_t height;

    /* 1px wide lines in EGA colours! 0 black 1 blue 2 green 3 cyan 4 red 5 violet 6 gray 7 orange 8-f same but bright */
    xcb_gcontext_t gc_thin_line[16];
    /* 2px wide lines in EGA colours! */
    xcb_gcontext_t gc_medium_line[16];
    /* 3px wide lines in EGA colours! */
    xcb_gcontext_t gc_thick_line[16];

    char *title;
    size_t titlelen;

    int state;

    x11winpath **paths;
    int npaths;
} x11win;

static xcb_gc_t gc_font_get(x11win *xw, const char *font_name);

void x11_init_window(x11win *xw);
x11win *xw_set_title(x11win *xw, char *);
x11win *xw_map(x11win *xw);

x11win *xw_run(x11win *xw);
x11win *xw_check_for_error(x11win *xw);

x11win *xw_set_paths(x11win *xw, path **paths, uint8_t style,
                     uint16_t xoff, uint16_t yoff);

x11win *xw_draw_all_paths(x11win *xw);

static void draw_paths(x11win *xw);
static void draw_labels(x11win *xw);

void xw_init(x11win *xw);
x11win *xw_deinit(x11win *xw);

#define EGA_BLACK             0x0      /* 0x0 */
#define EGA_DARK_BLUE         0xaa     /* 0x1 */
#define EGA_DARK_GREEN        0xaa00   /* 0x2 */
#define EGA_DARK_CYAN         0xaaaa   /* 0x3 */
#define EGA_DARK_RED          0xaa0000 /* 0x4 */
#define EGA_DARK_VIOLET       0xaa00aa /* 0x5 */
#define EGA_MID_GRAY          0xaaaaaa /* 0x6 */
#define EGA_DARK_ORANGE       0xaa5500 /* 0x7 */
#define EGA_DARK_GRAY         0x555555 /* 0x8 */
#define EGA_BLUE              0x5555ff /* 0x9 */
#define EGA_GREEN             0x55ff55 /* 0xa */
#define EGA_CYAN              0x55ffff /* 0xb */
#define EGA_RED               0xff5555 /* 0xc */
#define EGA_PURPLE            0xff55ff /* 0xd */
#define EGA_YELLOW            0xffff55 /* 0xe */
#define EGA_WHITE             0xffffff /* 0xf */

/**
 *		rrggbb
 *
 * black	000000
 *
 * red		ff0000
 * green	00ff00
 * blue		0000ff
 * violet	ff00ff
 * cyan		00ffff
 * yellow	ffff00
 *
 *
 *
 */

#define LINE_THICKNESS_THIN   1
#define LINE_THICKNESS_MEDIUM 2
#define LINE_THICKNESS_THICK  3

#define XW_LINE_THICK         0x80
#define XW_LINE_MEDIUM        0x40
