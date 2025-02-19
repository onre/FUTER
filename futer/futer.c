#include "futer.h"
#include "../os.h"
#include "../x11.h"

static futer_screen *screen;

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
