#pragma once

#include "flucky-luke.h"

static xcb_gc_t
gc_font_get (xcb_connection_t *c,
             xcb_screen_t     *screen,
             xcb_window_t      window,
             const char       *font_name);

void x11_init_window(int width, int height);

void x11_draw(void);

static void draw_paths(void);
static void draw_labels(void);

void x11_deinit(void);

#define WHAT_NEXT_REDRAW (1 << 0)
#define WHAT_NEXT_RECONF (1 << 1)
#define WHAT_NEXT_QUIT   (1 << 15)
