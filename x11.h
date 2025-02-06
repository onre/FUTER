#pragma once

#include <xcb/xcb.h>

static xcb_gc_t
gc_font_get (xcb_connection_t *c,
             xcb_screen_t     *screen,
             xcb_window_t      window,
             const char       *font_name);

void init_window(int width, int height);
void draw_paths(void);
void draw_labels(void);
