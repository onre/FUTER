#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>
#include <xcb/xproto.h>

#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"

xcb_connection_t *c;
xcb_screen_t *screen;
xcb_window_t win;

void x11_init_window(int width, int height) {

    uint32_t mask = 0;
    uint32_t values[2];

    c         = xcb_connect(NULL, NULL);

    screen    = xcb_setup_roots_iterator(xcb_get_setup(c)).data;

    win       = xcb_generate_id(c);

    mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    values[0] = screen->black_pixel;
    values[1] = XCB_EVENT_MASK_EXPOSURE;

    xcb_create_window(
        c,                             /* Connection          */
        XCB_COPY_FROM_PARENT,          /* depth (same as root)*/
        win,                           /* window Id           */
        screen->root,                  /* parent window       */
        0, 0,                          /* x, y                */
        width, height,                 /* width, height       */
        0,                             /* border_width        */
        XCB_WINDOW_CLASS_INPUT_OUTPUT, /* class               */
        screen->root_visual,           /* visual              */
        mask, values);                 /* masks, not used yet */

                                       /* Set the title of the window */
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, win, XCB_ATOM_WM_NAME,
                        XCB_ATOM_STRING, 8, 11, "HP-GL plot");

    xcb_map_window(c, win);

    xcb_flush(c);
}

static void draw_paths(void) {
    xcb_gcontext_t gcs[8];
    uint32_t mask = 0;
    uint32_t values[3];
    xcb_point_t tline[512];

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH
           | XCB_GC_GRAPHICS_EXPOSURES;

    for (int i = 0; i < 8; i++) {
        gcs[i]    = xcb_generate_id(c);
        values[0] = pens[i].argb;
        values[1] = 1;
        values[2] = 0;
        xcb_create_gc(c, gcs[i], win, mask, values);
    }

    for (int i = 0; i < npaths; i++) {
        uint32_t points_len = 0;
        memset(&tline, 0, sizeof(xcb_point_t));
        for (int j = 0; j < paths[i]->npoints; j++) {
            tline[j].x = paths[i]->points[j].x;
            tline[j].y = paths[i]->points[j].y * 9 / 16;
            points_len++;
        }

        mask      = XCB_GC_LINE_WIDTH;
        values[0] = (points_len > 2) ? 3 : 1;
        values[1] = 0;
        xcb_change_gc(c, gcs[paths[i]->path_pen->index], mask, values);

        xcb_poly_line(c, XCB_COORD_MODE_ORIGIN, win,
                      gcs[paths[i]->path_pen->index], points_len,
                      tline);
    }
}

static void draw_labels(void) {
    xcb_void_cookie_t cookie_gc;
    xcb_void_cookie_t cookie_text;
    xcb_generic_error_t *error;
    xcb_gcontext_t gc;
    uint8_t length;

    gc = gc_font_get(c, screen, win, "10x20");

    for (int i = 0; i < nlabels; i++) {
        cookie_text = xcb_image_text_8_checked(
            c, strlen(labels[i]->text), win, gc, labels[i]->p.x,
            labels[i]->p.y / 16 * 9, labels[i]->text);

        error = xcb_request_check(c, cookie_text);

        if (error) {
            fprintf(stderr, "ERROR: can't paste text : %d\n",
                    error->error_code);
            // xcb_disconnect (c);
            // exit (-1);
        }
    }

    cookie_gc = xcb_free_gc(c, gc);
    error     = xcb_request_check(c, cookie_gc);

    if (error) {
        fprintf(stderr, "ERROR: can't free gc : %d\n",
                error->error_code);
        // xcb_disconnect(c);
        // exit(-1);
    }
}

static xcb_gc_t gc_font_get(xcb_connection_t *c, xcb_screen_t *screen,
                            xcb_window_t window,
                            const char *font_name) {
    uint32_t value_list[4];
    xcb_void_cookie_t cookie_font;
    xcb_void_cookie_t cookie_gc;
    xcb_generic_error_t *error;
    xcb_font_t font;
    xcb_gcontext_t gc;
    uint32_t mask;

    font = xcb_generate_id(c);
    cookie_font =
        xcb_open_font_checked(c, font, strlen(font_name), font_name);

    error = xcb_request_check(c, cookie_font);
    if (error) {
        fprintf(stderr, "ERROR: can't open font : %d\n",
                error->error_code);
        xcb_disconnect(c);
        return -1;
    }

    gc            = xcb_generate_id(c);
    mask          = XCB_GC_FOREGROUND | XCB_GC_FONT;
    value_list[0] = pens[7].argb;
    value_list[1] = font;
    cookie_gc = xcb_create_gc_checked(c, gc, window, mask, value_list);
    error     = xcb_request_check(c, cookie_gc);

    if (error) {
        fprintf(stderr, "ERROR: can't create gc : %d\n",
                error->error_code);
        // xcb_disconnect (c);
        // exit (-1);
    }

    cookie_font = xcb_close_font_checked(c, font);
    error       = xcb_request_check(c, cookie_font);
    if (error) {
        fprintf(stderr, "ERROR: can't close font : %d\n",
                error->error_code);
        // 	xcb_disconnect (c);
        // exit (-1);
    }

    return gc;
}

void x11_draw(void) {
    xcb_generic_event_t *e;

    while ((e = xcb_wait_for_event(c))) {
        switch (e->response_type & ~0x80) {
        case XCB_EXPOSE:
            draw_labels();
            draw_paths();
            break;
        default:
            break;
        }
        xcb_flush(c);
    }

    free(e);
}

void x11_deinit(void) { xcb_disconnect(c); }
