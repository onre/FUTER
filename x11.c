#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <xcb/xcb.h>
#include <xcb/xcb_aux.h>
#include <xcb/xcb_atom.h>
#include <xcb/xproto.h>
#include <xcb/xcb_icccm.h>

#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"
#include "scaler.h"

xcb_void_cookie_t cookie;

uint32_t xw_default_palette[] = {
    EGA_BLACK,     EGA_DARK_BLUE,   EGA_DARK_GREEN, EGA_DARK_CYAN,
    EGA_DARK_RED,  EGA_DARK_VIOLET, EGA_MID_GRAY,   EGA_DARK_ORANGE,
    EGA_DARK_GRAY, EGA_BLUE,        EGA_GREEN,      EGA_CYAN,
    EGA_RED,       EGA_PURPLE,      EGA_YELLOW,     EGA_WHITE,
};

x11win *xw_set_title(x11win *xw, char *title) {
    if (!(xw->state & XW_STATE_INITIALIZED)) {
        eprintf("xw_set_title(): xw instance not initialized\n");
        return NULL;
    }
    xw->title    = strdup(title);
    xw->titlelen = strlen(xw->title);
    xcb_change_property(xw->conn, XCB_PROP_MODE_REPLACE, xw->win,
                        XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8,
                        xw->titlelen, xw->title);
    return xw;
}

x11win *xw_map(x11win *xw) {

    xcb_map_window(xw->conn, xw->win);

    xcb_flush(xw->conn);

    return xw;
}

void x11_init_window(x11win *xw) { eprintf("i am deprecated :(\n"); }

void xw_init(x11win *xw) {
    scaler_state *scaler_state_p;
    uint32_t mask = 0;
    uint32_t values[4];
    xcb_size_hints_t hints;

    xw->initial_width          = xw->width;
    xw->initial_height         = xw->height;

    scaler_state_p             = calloc(1, sizeof(scaler_state));

    scaler_state_p->out.width  = xw->width;
    scaler_state_p->out.height = xw->height;

    xw->scaler                 = scaler_init(scaler_state_p);

    xw->conn                   = xcb_connect(NULL, NULL);

    xw->screen = xcb_setup_roots_iterator(xcb_get_setup(xw->conn)).data;
    xw->win    = xcb_generate_id(xw->conn);

    if (xw->conn && xw->screen && xw->win)
        xw->state |= XW_STATE_INITIALIZED;

    mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    values[0] = xw->screen->black_pixel;
    values[1] = XCB_EVENT_MASK_EXPOSURE
                | XCB_EVENT_MASK_STRUCTURE_NOTIFY
                | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE;

    xcb_create_window(
        xw->conn,                      /* Connection          */
        XCB_COPY_FROM_PARENT,          /* depth (same as root)*/
        xw->win,                       /* window Id           */
        xw->screen->root,              /* parent window       */
        1600, 1024,                    /* x, y                */
        xw->width, xw->height,         /* width, height       */
        0,                             /* border_width        */
        XCB_WINDOW_CLASS_INPUT_OUTPUT, /* class               */
        xw->screen->root_visual,       /* visual              */
        mask, values);                 /* masks */

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH | XCB_GC_CAP_STYLE
           | XCB_GC_JOIN_STYLE;

    for (int i = 0; i < 16; i++) {
        xw->gc_thin_line[i] = xcb_generate_id(xw->conn);
        values[0]           = xw_default_palette[i];
        values[1]           = LINE_THICKNESS_THIN;
        values[2]           = XCB_CAP_STYLE_ROUND;
        values[3]           = XCB_JOIN_STYLE_ROUND;

        xcb_create_gc(xw->conn, xw->gc_thin_line[i], xw->win, mask,
                      values);

        xw->gc_medium_line[i] = xcb_generate_id(xw->conn);
        values[1]             = LINE_THICKNESS_MEDIUM;

        xcb_create_gc(xw->conn, xw->gc_medium_line[i], xw->win, mask,
                      values);

        xw->gc_thick_line[i] = xcb_generate_id(xw->conn);
        values[1]            = LINE_THICKNESS_THICK;

        xcb_create_gc(xw->conn, xw->gc_thick_line[i], xw->win, mask,
                      values);
        xcb_aux_sync(xw->conn);
    }
    xw_check_for_error(xw);
}

x11win *xw_set_paths(x11win *xw, path **paths, uint8_t style,
                     uint16_t xoff, uint16_t yoff) {
    path **pathp;

    pathp = paths;

    if (!xw->paths) {
        xw->paths  = calloc(1024, sizeof(x11winpath *));
        xw->npaths = 0;
    }

    while (*pathp != NULL) {
        xw->paths[xw->npaths]        = calloc(1, sizeof(x11winpath));
        xw->paths[xw->npaths]->style = style;
        xw->paths[xw->npaths]->xoff  = xoff;
        xw->paths[xw->npaths]->yoff  = yoff;
        xw->paths[xw->npaths]->path  = *pathp;

        xw->npaths++;

        pathp++;
    }
    return xw;
}

x11win *xw_draw_all_paths(x11win *xw) {
    x11winpath **pathp;
    xcb_gcontext_t *gc;
    xcb_gcontext_t testgc;
    xcb_point_t tline[8192];
    uint32_t mask = 0;
    uint32_t values[2];

    mask      = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;

    values[0] = 0xffffff;
    values[1] = LINE_THICKNESS_THIN;

    xcb_create_gc(xw->conn, testgc, xw->win, mask, values);

    xcb_flush(xw->conn);

    if (xw->paths == NULL)
        return xw;

    pathp = xw->paths;

    while (*pathp != NULL) {
        uint32_t points_len = 0;

        if ((*pathp)->style & XW_LINE_THICK)
            gc = &xw->gc_thick_line[(*pathp)->style & 0xf];
        else if ((*pathp)->style & XW_LINE_MEDIUM)
            gc = &xw->gc_medium_line[(*pathp)->style & 0xf];
        else
            gc = &xw->gc_thin_line[(*pathp)->style & 0xf];


        memset(&tline, 0, sizeof tline);

        for (int i = 0; i < (*pathp)->path->npoints && i < 8192; i++) {
            tline[i].x = scaler_x_to_out_x(xw->scaler,
                                           (*pathp)->path->points[i].x
                                               + (*pathp)->xoff);
            tline[i].y = scaler_y_to_out_y(xw->scaler,
                                           (*pathp)->path->points[i].y
                                               + (*pathp)->yoff);
            points_len++;
        }


#if 0
        for (int i = 0; i < points_len; i++)
            eprintf(" tline  %d %d\n", tline[0].x, tline[0].y);
#endif

        xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win, *gc,
                      points_len, tline);

        pathp++;
    }

    return xw;
}

static void draw_grid(x11win *xw) {
    xcb_gcontext_t gcs[8];
    uint32_t mask = 0;
    uint32_t values[3];
    xcb_point_t tline[16];
    int ti;

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH
           | XCB_GC_GRAPHICS_EXPOSURES;

    for (int i = 0; i < 8; i++) {
        gcs[i]    = xcb_generate_id(xw->conn);
        values[0] = EGA_DARK_GRAY;
        values[1] = 1;
        values[2] = 0;
        xcb_create_gc(xw->conn, gcs[i], xw->win, mask, values);
    }

    mask      = XCB_GC_LINE_WIDTH;
    values[0] = 1;
    values[1] = 0;
    xcb_change_gc(xw->conn, gcs[6], mask, values);
    for (int y = 20; y < xw->height; y += 20) {
        memset(&tline, 0, sizeof(xcb_point_t));

        tline[0].x = y;
        tline[0].y = 0;
        tline[1].x = y;
        tline[1].y = xw->width;

        xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win, gcs[6],
                      2, tline);

        memset(&tline, 0, sizeof(xcb_point_t));

        tline[0].x = 0;
        tline[0].y = y;
        tline[1].x = xw->height;
        tline[1].y = y;

        xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win, gcs[6],
                      2, tline);
    }

    memset(&tline, 0, sizeof(xcb_point_t));

    tline[0].x = 0;
    tline[0].y = 160;
    tline[1].x = 320;
    tline[1].y = 160;

    xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win, gcs[7], 2,
                  tline);

    tline[0].x = 160;
    tline[0].y = 0;
    tline[1].x = 160;
    tline[1].y = 320;

    xcb_poly_line(xw->conn, XCB_COORD_MODE_ORIGIN, xw->win, gcs[7], 2,
                  tline);
}

static void draw_labels(x11win *xw) {
    xcb_void_cookie_t cookie_gc;
    xcb_void_cookie_t cookie_text;
    xcb_generic_error_t *error;
    xcb_gcontext_t gc;
    uint8_t length;

    gc = gc_font_get(xw, "10x20");

#if 0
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
#endif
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
    value_list[0] = EGA_WHITE;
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
    int ret;

    switch (keycode) {
    case 10: /* 1 */
        xw->width  = xw->initial_width;
        xw->height = xw->initial_height;

        xw->state |= XW_STATE_RECONF;
        break;
    case 24: /* q */
        xw->state |= XW_STATE_QUIT;
    default:
        ret = 0;
    };
    return ret;
}

x11win *xw_redraw(x11win *xw) {
    if (xw->state & XW_STATE_RECONF) {
        uint32_t values[3];

        values[0] = xw->width;
        values[1] = xw->height;
        values[2] = 0;

        xcb_configure_window(
            xw->conn, xw->win,
            XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, values);
        scaler_set_out(xw->scaler, xw->width, xw->height);

        xcb_clear_area(xw->conn, 1, xw->win, 0, 0, xw->width,
                       xw->height);

        xw->state &= ~XW_STATE_RECONF;
    }
#if 0
    draw_grid(xw);

    draw_labels(xw);
#endif
    /* draw_paths(xw); */
    xw_draw_all_paths(xw);

    xcb_aux_sync(xw->conn);

    xw->state &= ~XW_STATE_REDRAW;

    return xw;
}

x11win *xw_handle_error(x11win *xw, xcb_generic_error_t *error) {
    switch (error->error_code) {
    case 9:
        eprintf("X11 error! Drawable: ");
        switch (error->major_code) {
        case 55:
            eprintf("CreateGC: minor %d resid %d\n", error->minor_code,
                    error->resource_id);
            break;
        case 56:
            eprintf("ChangeGC: minor %d resid %d\n", error->minor_code,
                    error->resource_id);
            break;
        default:
            eprintf("major_code %d minor_code %d resource_id %d\n",
                    error->major_code, error->minor_code,
                    error->resource_id);
            break;
        }
        break;
    default:
        eprintf(
            "X11 error! error_code %d major_code %d minor_code %d resource_id %d\n",
            error->error_code, error->major_code, error->minor_code,
            error->resource_id);
    }

    return xw;
}

x11win *xw_check_for_error(x11win *xw) {
    xcb_generic_event_t *e;
    static int got_error;

    while ((e = xcb_poll_for_event(xw->conn))) {
        switch (e->response_type & ~0x80) {
        case 0:
            auto error = (xcb_generic_error_t *) e;
            xw_handle_error(xw, error);
            got_error = 1;
            break;
        default:
            break;
        }
        free(e);
    }

    if (got_error) {
        xw_deinit(xw);
        exit(-1);
    }

    return xw;
}

x11win *xw_run(x11win *xw) {
    xcb_generic_event_t *e;

    while ((e = xcb_wait_for_event(xw->conn))) {
        switch (e->response_type & ~0x80) {
        case XCB_EXPOSE:
            xw->state |= XW_STATE_REDRAW;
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

            xw->state |= XW_STATE_REDRAW;

            break;
        case XCB_KEY_RELEASE: /* - 20 + 61 q 71 */
            handle_key(xw, ((xcb_key_press_event_t *) e)->detail);
            break;
        default:
            break;
        }

        if (xw->state & XW_STATE_QUIT)
            break;
        if (xw->state & (XW_STATE_REDRAW | XW_STATE_RECONF))
            xw_redraw(xw);
        xcb_flush(xw->conn);
    }
    free(e);
    return xw_deinit(xw);
}

x11win *xw_deinit(x11win *xw) {
    xcb_disconnect(xw->conn);
    xw->state = 0;
    return xw;
}
