#pragma once

#include "flucky-luke.h"

#include "scaler.h"

typedef struct x11win {
    xcb_connection_t *conn;
    xcb_screen_t *screen;
    xcb_window_t win;

    scaler_state *scaler;
    
    uint16_t initial_width;
    uint16_t initial_height;
    uint16_t width;
    uint16_t height;
} x11win;

static xcb_gc_t
gc_font_get (x11win *xw,
             const char       *font_name);

void x11_init_window(x11win *xw);

void x11_draw(x11win *xw);

static void draw_paths(x11win *xw);
static void draw_labels(x11win *xw);

void x11_deinit(x11win *xw);

#define WHAT_NEXT_REDRAW (1 << 0)
#define WHAT_NEXT_RECONF (1 << 1)
#define WHAT_NEXT_QUIT   (1 << 15)

