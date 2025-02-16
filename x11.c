#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>
#include <xcb/xproto.h>

#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"
#include "scaler.h"

void x11_init_window(x11win *xw) {
    scaler_state *scaler_state_p;
    uint32_t mask = 0;
    uint32_t values[2];

    xw->initial_width          = xw->width;
    xw->initial_height         = xw->height;

    scaler_state_p             = calloc(1, sizeof(scaler_state));

    scaler_state_p->out.width  = xw->width;
    scaler_state_p->out.height = xw->height;

    xw->scaler                 = scaler_init(scaler_state_p);

    xw->conn                   = xcb_connect(NULL, NULL);

    xw->screen = xcb_setup_roots_iterator(xcb_get_setup(xw->conn)).data;

    xw->win    = xcb_generate_id(xw->conn);

    mask       = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    values[0]  = xw->screen->black_pixel;
    values[1]  = XCB_EVENT_MASK_EXPOSURE
                | XCB_EVENT_MASK_STRUCTURE_NOTIFY
                | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE;

    xcb_create_window(
        xw->conn,                      /* Connection          */
        XCB_COPY_FROM_PARENT,          /* depth (same as root)*/
        xw->win,                       /* window Id           */
        xw->screen->root,              /* parent window       */
        0, 0,                          /* x, y                */
        xw->width, xw->height,         /* width, height       */
        0,                             /* border_width        */
        XCB_WINDOW_CLASS_INPUT_OUTPUT, /* class               */
        xw->screen->root_visual,       /* visual              */
        mask, values);                 /* masks, not used yet */

                                       /* Set the title of the window */
    xcb_change_property(xw->conn, XCB_PROP_MODE_REPLACE, xw->win,
                        XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, 11,
                        "HP-GL plot");

    xcb_map_window(xw->conn, xw->win);

    xcb_flush(xw->conn);
}

static void draw_paths(x11win *xw) {
    xcb_gcontext_t gcs[8];
    uint32_t mask = 0;
    uint32_t values[3];
    xcb_point_t tline[512];

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH
           | XCB_GC_GRAPHICS_EXPOSURES;

    for (int i = 0; i < 8; i++) {
        gcs[i]    = xcb_generate_id(xw->conn);
        values[0] = pens[i].argb;
        values[1] = 1;
        values[2] = 0;
        xcb_create_gc(xw->conn, gcs[i], xw->win, mask, values);
    }

    for (int i = 0; i < npaths; i++) {
        uint32_t points_len = 0;
        memset(&tline, 0, sizeof(xcb_point_t));

        for (int j = 0; j < paths[i]->npoints; j++) {
            tline[j].x =
                scaler_x_to_out_x(xw->scaler, paths[i]->points[j].x);
            /* 9/16 scaling was here, set 100/56 to achieve */
            tline[j].y =
                scaler_y_to_out_y(xw->scaler, paths[i]->points[j].y);
            points_len++;
        }

        mask      = XCB_GC_LINE_WIDTH;
        values[0] = (points_len > 2) ? 3 : 1;
        values[1] = 0;
        xcb_change_gc(xw->conn, gcs[paths[i]->path_pen->index], mask,
                      values);

        xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win,
                      gcs[paths[i]->path_pen->index], points_len,
                      tline);
    }
}

static void draw_labels(x11win *xw) {
    xcb_void_cookie_t cookie_gc;
    xcb_void_cookie_t cookie_text;
    xcb_generic_error_t *error;
    xcb_gcontext_t gc;
    uint8_t length;

    gc = gc_font_get(xw, "10x20");

    for (int i = 0; i < nlabels; i++) {
        cookie_text = xcb_image_text_8_checked(
            xw->conn, strlen(labels[i]->text), xw->win, gc,
            scaler_x_to_out_x(xw->scaler, labels[i]->p.x),
            scaler_y_to_out_y(xw->scaler, labels[i]->p.y),
            labels[i]->text);

        error = xcb_request_check(xw->conn, cookie_text);

        if (error) {
            fprintf(stderr, "ERROR: can't paste text : %d\n",
                    error->error_code);
            // xcb_disconnect (xw->conn);
            // exit (-1);
        }
    }

    cookie_gc = xcb_free_gc(xw->conn, gc);
    error     = xcb_request_check(xw->conn, cookie_gc);

    if (error) {
        fprintf(stderr, "ERROR: can't free gc : %d\n",
                error->error_code);
        // xcb_disconnect(xw->conn);
        // exit(-1);
    }
}

static xcb_gc_t gc_font_get(x11win *xw, const char *font_name) {
    uint32_t value_list[4];
    xcb_void_cookie_t cookie_font;
    xcb_void_cookie_t cookie_gc;
    xcb_generic_error_t *error;
    xcb_font_t font;
    xcb_gcontext_t gc;
    uint32_t mask;

    font        = xcb_generate_id(xw->conn);
    cookie_font = xcb_open_font_checked(xw->conn, font,
                                        strlen(font_name), font_name);

    error       = xcb_request_check(xw->conn, cookie_font);
    if (error) {
        fprintf(stderr, "ERROR: can't open font : %d\n",
                error->error_code);
        xcb_disconnect(xw->conn);
        return -1;
    }

    gc            = xcb_generate_id(xw->conn);
    mask          = XCB_GC_FOREGROUND | XCB_GC_FONT;
    value_list[0] = pens[7].argb;
    value_list[1] = font;
    cookie_gc =
        xcb_create_gc_checked(xw->conn, gc, xw->win, mask, value_list);
    error = xcb_request_check(xw->conn, cookie_gc);

    if (error) {
        fprintf(stderr, "ERROR: can't create gc : %d\n",
                error->error_code);
        // xcb_disconnect (xw->conn);
        // exit (-1);
    }

    cookie_font = xcb_close_font_checked(xw->conn, font);
    error       = xcb_request_check(xw->conn, cookie_font);
    if (error) {
        fprintf(stderr, "ERROR: can't close font : %d\n",
                error->error_code);
        // 	xcb_disconnect (xw->conn);
        // exit (-1);
    }

    return gc;
}

int handle_key(x11win *xw, int keycode) {
    uint32_t values[3];
    int ret;

    switch (keycode) {
    case 10: /* 1 */
        values[0] = xw->width = xw->initial_width;
        values[1] = xw->height = xw->initial_height;
        values[2]              = 0;

        xcb_configure_window(
            xw->conn, xw->win,
            XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, values);

        ret = WHAT_NEXT_RECONF;
        break;
    case 24: /* q */
        return WHAT_NEXT_QUIT;
    default:
        return 0;
    };
}

void x11_draw(x11win *xw) {
    xcb_generic_event_t *e;

    while ((e = xcb_wait_for_event(xw->conn))) {
        static int what_next;

        what_next = 0;

        switch (e->response_type & ~0x80) {
        case XCB_EXPOSE:
            eprintf(" -- expose\n");
            what_next = WHAT_NEXT_REDRAW;
            break;
        case XCB_CONFIGURE_NOTIFY:
            auto cfgnotify = (xcb_configure_notify_event_t *) e;
            if (((cfgnotify->width != xw->width)
                 || (cfgnotify->height != xw->height))) {
                xw->width  = cfgnotify->width;
                xw->height = cfgnotify->height;
            }

            eprintf(" -- resize: %d x %d\n", xw->width, xw->height);
            scaler_set_out(xw->scaler, xw->width, xw->height);

            xcb_clear_area(xw->conn, 1, xw->win, 0, 0, xw->width,
                           xw->height);

            what_next = WHAT_NEXT_REDRAW;

            break;
        case XCB_KEY_RELEASE: /* - 20 + 61 q 71 */
            what_next =
                handle_key(xw, ((xcb_key_press_event_t *) e)->detail);
            break;
        default:
            break;
        }

        if (what_next & (WHAT_NEXT_REDRAW | WHAT_NEXT_RECONF)) {
            if (what_next & WHAT_NEXT_RECONF) {
                scaler_set_out(xw->scaler, xw->width, xw->height);

                xcb_clear_area(xw->conn, 1, xw->win, 0, 0, xw->width,
                               xw->height);
            }
            draw_labels(xw);
            draw_paths(xw);
        } else if (what_next == WHAT_NEXT_QUIT) {
            ;
        }

        xcb_flush(xw->conn);
    }
    x11_deinit(xw);
}

void x11_deinit(x11win *xw) { xcb_disconnect(xw->conn); }
