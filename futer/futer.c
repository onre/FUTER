#include "futer.h"
#include "../os.h"
#include "../x11.h"

futer_screen *screen;

uint32_t futid_create(void) {
    static uint32_t futid;

    dprintf(DP_PREFIX "create futid: %d\n", futid);

    return futid++;
}

void futer_init(void) {
    xcb_screen_iterator_t iter;
    int screen_number;

    screen = calloc(1, sizeof(futer_screen));
    if (!screen)
        NOPE("calloc");

    screen->xcb_conn = xcb_connect(NULL, &screen_number);

    iter = xcb_setup_roots_iterator(xcb_get_setup(screen->xcb_conn));

    for (; iter.rem; --screen_number, xcb_screen_next(&iter))
        if (screen_number == 0) {
            screen->xcb_screen = iter.data;
            break;
        }

    if (!screen->xcb_screen)
        NOPE("iterator can not find a screen");

    screen->width      = screen->xcb_screen->width_in_pixels;
    screen->height     = screen->xcb_screen->height_in_pixels;
    screen->root_depth = screen->xcb_screen->root_depth;

    dprintf(DP_PREFIX "screen %d: %d x %d pixels, %d bpp\n",
            screen->xcb_screen->root, screen->width, screen->height,
            screen->root_depth);
}

void futer_handle_xcb_error(xcb_generic_error_t *error) {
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
}

futer_screen *futer_get_screen(void) { return screen; }

void futer_deinit(void) { dprintf(DP_PREFIX "...see you?\n"); }

void futer_check_xcb_error(void) {
    xcb_generic_event_t *e;
    xcb_generic_error_t *error;
    static int got_error;

    while ((e = xcb_poll_for_event(screen->xcb_conn))) {
        switch (e->response_type & ~0x80) {
        case 0:
            error = (xcb_generic_error_t *) e;
            futer_handle_xcb_error(error);
            got_error = 1;
            break;
        default:
            break;
        }
        free(e);
    }

    if (got_error) {
        futer_deinit();
        exit(-1);
    }
}

futer_string *futer_string_new(char *str) {
    futer_string *ret;
    int len;

    ret = calloc(1, sizeof(futer_string));
    if (!ret)
        NOPE("calloc");

    OF_FUTYPE(ret, FUTYPE_STRING);

    len = -1;

    if (str == NULL || *str == 0) {
        ret->len   = 1;
        ret->bytes = calloc(1, 1);
        if (!ret->bytes)
            NOPE("calloc");
    } else {
        char *p;
        p = str;
        for (int i = 0; i < FUTER_STRING_MAX; i++) {
            if (!*p) {
                len = i + 1;
                break;
            }
            p++;
        }

        if (len == -1)
            NOPE("futer_string_new: *str longer than FUTER_STRING_MAX");

        ret->len   = len;
        ret->bytes = calloc(1, len);
        if (!ret->bytes)
            NOPE("calloc");
        memcpy(ret->bytes, str, len - 1);
    }

    return ret;
}

void futer_yield(void (*callback)(void)) {
    xcb_generic_event_t *e;

    while ((e = xcb_wait_for_event(screen->xcb_conn))) {
        switch (e->response_type & ~0x80) {
        case XCB_EXPOSE:
            dprintf(DP_PREFIX "xcb expose\n");
            callback();
            break;
        case XCB_CONFIGURE_NOTIFY:
            dprintf(DP_PREFIX "xcb configure notify\n");
            break;
        default:
            break;
        }
        xcb_flush(screen->xcb_conn);
        futer_check_xcb_error();
    }
    free(e);
}

futer_colormap *futer_get_default_colormap(void) {
    static futer_colormap *default_colormap;

    if (!default_colormap) {
        default_colormap = calloc(1, sizeof(futer_colormap));
        if (!default_colormap)
            NOPE("calloc");

        default_colormap->bg  = EGA_BLACK;
        default_colormap->fg  = EGA_WHITE;
        default_colormap->ooh = EGA_CYAN;
        default_colormap->wow = EGA_PURPLE;
        default_colormap->yay = EGA_GREEN;
        default_colormap->nay = EGA_RED;
    }

    return default_colormap;
}

futer_style *futer_get_default_style(void) {
    static futer_style *default_style;

    if (!default_style) {
        default_style = calloc(1, sizeof(futer_style));
        if (!default_style)
            NOPE("calloc");
        default_style->border_width = 1;
        default_style->margin       = 4;
        default_style->padding      = 4;
        default_style->colormap     = futer_get_default_colormap();
    }

    return default_style;
}

futer_label *futer_get_default_label(void) {
    static futer_label *default_label;

    if (!default_label) {
        default_label = calloc(1, sizeof(futer_label));
        if (!default_label)
            NOPE("calloc");
        OF_FUTYPE(default_label, FUTYPE_LABEL);
        default_label->text = futer_string_new("lorem ipsum");
    }

    return default_label;
}

futer_state *futer_state_new(void) {
    futer_state *ret;

    ret = calloc(1, sizeof(futer_state));
    if (!ret)
        NOPE("calloc");

    OF_FUTYPE(ret, FUTYPE_STATE);

    return ret;
}

futer_point *futer_point_new(int16_t x, int16_t y) {
    futer_point *ret;

    ret = calloc(1, sizeof(futer_point));
    if (!ret)
        NOPE("calloc");

    ret->x = x;
    ret->y = y;

    return ret;
}

futer_size *futer_size_new(uint16_t width, uint16_t height) {
    futer_size *ret;

    ret = calloc(1, sizeof(futer_size));
    if (!ret)
        NOPE("calloc");

    ret->width  = width;
    ret->height = height;

    return ret;
}

/**
 * returns a polyline with npoints points allocated.
 */
futer_polyline *futer_polyline_new(int npoints) {
    futer_polyline *ret;

    ret = calloc(1, sizeof(futer_polyline));
    if (!ret)
        NOPE("calloc");

    ret->points  = calloc(npoints, sizeof(futer_point));
    ret->apoints = npoints;
}

void futer_draw(futer_window *win, futer_drawinfo **dip) {
    futer_drawinfo **dipp;

    dipp = dip;

    while (*dipp != NULL) {
        futer_polyline **plp;
        plp = (*dipp)->polylines;
        while (*plp) {
            xcb_poly_line(screen->xcb_conn, XCB_COORD_MODE_ORIGIN,
                          win->win, (*plp)->pen, (*plp)->npoints,
                          (xcb_point_t *) *(*plp)->points);
            plp++;
        }
        dipp++;
    }
}
