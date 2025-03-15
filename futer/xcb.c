#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "xcb.h"

#define FUTER_INITIAL_XIDS 8192

static futer_xcb_id_usage_map_t *futer_xcb_id_usage_map;

typedef struct futer_xcb_id_usage_str {
    const futer_xcb_id_usage_enum usage;
    const char *desc;
} futer_xcb_id_usage_str_t;

static const futer_xcb_id_usage_str_t _usage_map[] = {
    {FUTER_XI_OTHER, "other"},
    {FUTER_XI_PEN_GC, "pen gc"},
    {FUTER_XI_COPYAREA_GC, "copyarea gc"},
    {FUTER_XI_WINDOW, "window"},
    {FUTER_XI_PIXMAP, "pixmap"},
    {FUTER_XI_FRONTBUF, "frontbuf"},
    {FUTER_XI_BACKBUF, "backbuf"},
    {FUTER_XI_SCRATCHPAD, "scratchpad"},
    {FUTER_XI_MASK, "mask"},
    {FUTER_XI_CLEAR_GC, "clear gc"},
};
static const int _usage_cnt =
    sizeof _usage_map / sizeof(futer_xcb_id_usage_str_t);

static char *futer_xcb_id_str(futer_xcb_id_t *fxip) {
    const char *ustr = NULL;
    char *tstr;

    if (!fxip) return NULL;
    if (!fxip->_str) {
        for (int i = 0; i < _usage_cnt; i++)
            if (_usage_map[i].usage == fxip->usage) {
                ustr = _usage_map[i].desc;
                break;
            }
        if (!ustr) NOPE("unknown xcb id usage\n");

        tstr = FUPR(fxip->owner);
        asprintf(&fxip->_str, "%s (%s)", tstr, ustr);
    }
    return fxip->_str;
}

uint32_t futer_get_xcb_id(void *owner, futer_xcb_id_usage_enum usage) {
    futer_xcb_id_t *fxip;
    uint32_t ret;

    if (!futer_xcb_id_usage_map) {
        calloc_and_check(
            futer_xcb_id_usage_map, 1, sizeof(futer_xcb_id_usage_map_t)
        );
        calloc_and_check(
            futer_xcb_id_usage_map->ids,
            FUTER_INITIAL_XIDS,
            sizeof(futer_xcb_id_t *)
        );
        futer_xcb_id_usage_map->aids = FUTER_INITIAL_XIDS;
    }

    if (futer_xcb_id_usage_map->nids == futer_xcb_id_usage_map->aids)
        reallocarray_and_check(
            futer_xcb_id_usage_map->ids,
            (futer_xcb_id_usage_map->aids += FUTER_INITIAL_XIDS),
            sizeof(futer_xcb_id_t *)
        );

    ret = xcb_generate_id(_xcb_c);

    calloc_and_check(fxip, 1, sizeof(futer_xcb_id_t));

    fxip->xcb_id                                              = ret;
    fxip->owner                                               = owner;
    fxip->usage                                               = usage;



    futer_xcb_id_usage_map->ids[futer_xcb_id_usage_map->nids] = fxip;
    futer_xcb_id_usage_map->nids++;

    INCSTAT(xcbids);

    return ret;
}

char *futer_get_xcb_id_str(uint32_t xcb_id) {
    for (int i = 0; i < futer_xcb_id_usage_map->nids; i++)
        if (futer_xcb_id_usage_map->ids[i]->xcb_id == xcb_id)
            return futer_xcb_id_str(futer_xcb_id_usage_map->ids[i]);

    return NULL;
}

futer_xcb_id_t *futer_get_xcb_id_owner(uint32_t xcb_id) {
    for (int i = 0; i < futer_xcb_id_usage_map->nids; i++)
        if (futer_xcb_id_usage_map->ids[i]->xcb_id == xcb_id)
            return futer_xcb_id_usage_map->ids[i];

    return NULL;
}

static void futer_copyarea_gc_init(void) {
    uint32_t mask;
    uint32_t values[4];

    futer->screen->copyarea_gc =
        futer_get_xcb_id(futer, FUTER_XI_COPYAREA_GC);

    mask = XCB_GC_FOREGROUND | XCB_GC_BACKGROUND
           | XCB_GC_GRAPHICS_EXPOSURES;

    values[0] = futer->screen->xcb_screen->white_pixel;
    values[1] = futer->screen->xcb_screen->black_pixel;
    values[2] = 0;

    xcb_create_gc(
        _xcb_c,
        futer->screen->copyarea_gc,
        futer->screen->xcb_screen->root,
        mask,
        values
    );
}

void futer_xcb_wait_for_connection(void) {
    pthread_mutex_lock(&futer->mutex.xcbstate);
    while (futer->xcb_state != FUTER_XCB_STATE_CONNECTED)
        pthread_cond_wait(
            &futer->condvar.xcbstate_changed, &futer->mutex.xcbstate
        );
    pthread_mutex_unlock(&futer->mutex.xcbstate);
}

futer_xcb_state_t futer_xcb_state_get(void) {
    futer_xcb_state_t state;

    pthread_mutex_lock(&futer->mutex.xcbstate);
    state = futer->xcb_state;
    pthread_mutex_unlock(&futer->mutex.xcbstate);

    return state;
}

futer_xcb_state_t futer_xcb_state_set(futer_xcb_state_t newstate) {
    futer_xcb_state_t oldstate;

    pthread_mutex_lock(&futer->mutex.xcbstate);
    oldstate         = futer->xcb_state;
    futer->xcb_state = newstate;
    pthread_cond_broadcast(&futer->condvar.xcbstate_changed);
    pthread_mutex_unlock(&futer->mutex.xcbstate);

    return oldstate;
}

void futer_xcb_init(void) {
    xcb_screen_iterator_t screen_iterp;
    xcb_format_iterator_t format_iterp;
    xcb_depth_iterator_t depth_iterp;

    calloc_and_check(futer->screen, 1, sizeof(futer_screen));

    _xcb_c                   = xcb_connect(NULL, NULL);
    futer->screen->xcb_setup = xcb_get_setup(_xcb_c);

    futer_xcbevent_init();

    screen_iterp = xcb_setup_roots_iterator(futer->screen->xcb_setup);

    for (; screen_iterp.rem; xcb_screen_next(&screen_iterp))
        if (screen_iterp.data) {
            futer->screen->xcb_screen = screen_iterp.data;
            break;
        }

    if (!futer->screen->xcb_screen)
        futer_panic("can't connect to X server");

    depth_iterp =
        xcb_screen_allowed_depths_iterator(futer->screen->xcb_screen);

    for (; depth_iterp.rem; xcb_depth_next(&depth_iterp)) {
        if (!depth_iterp.data->visuals_len) continue;

        futer->screen->supported_depths |=
            _depth_to_bpp_t(depth_iterp.data->depth);
    }

    format_iterp =
        xcb_setup_pixmap_formats_iterator(futer->screen->xcb_setup);

    for (; format_iterp.rem; xcb_format_next(&format_iterp))
        futer->screen->supported_pixmap_depths |=
            _depth_to_bpp_t(format_iterp.data->depth);

    futer->screen->width  = futer->screen->xcb_screen->width_in_pixels;
    futer->screen->height = futer->screen->xcb_screen->height_in_pixels;
    futer->screen->root_depth = futer->screen->xcb_screen->root_depth;

    futer->screen->depth = _depth_to_bpp_t(futer->screen->root_depth);

    xcb_errors_context_new(_xcb_c, &futer->screen->xcb_errctx);

    calloc_and_check(
        futer->screen->windows,
        FUTER_INITIAL_WINDOWS,
        sizeof(futer_window_t *)
    );
    futer->screen->awindows = FUTER_INITIAL_WINDOWS;

    futer->screen->palette  = futer_palette_init();

    futer_color_scheme_init();

    debugprintf(
        D_MISC "screen %d: %d x %d pixels, %d bpp\n",
        futer->screen->xcb_screen->root,
        futer->screen->width,
        futer->screen->height,
        futer->screen->root_depth
    );

    futer_copyarea_gc_init();

    futer_xcb_state_set(FUTER_XCB_STATE_CONNECTED);
}

futer_window_t *futer_get_window_by_xcb_id(xcb_window_t wid) {
    for (int i = 0; i < futer->screen->nwindows; i++)
        if (futer->screen->windows[i]
            && futer->screen->windows[i]->window
            && futer->screen->windows[i]->window->xcb->drawable == wid)
            return futer->screen->windows[i];

    return NULL;
}

futer_pixel_t *futer_get_pixel_from_xcb_drawable(
    xcb_drawable_t xcb_drawable, futer_pixel_source_enum source,
    int16_t x, int16_t y
) {
    futer_pixel_t *pixelp;
    xcb_image_t *xcb_image;

    calloc_and_check(pixelp, 1, sizeof(futer_pixel_t));

    xcb_image = xcb_image_get(
        _xcb_c,
        xcb_drawable,
        x,
        y,
        1,
        1,
        FUTER_XCB_PLANE_MASK_ALL,
        XCB_IMAGE_FORMAT_Z_PIXMAP
    );

    if (!xcb_image) {
        pixelp->error = 1;
    } else {
        pixelp->source = source;
        pixelp->value  = xcb_image_get_pixel(xcb_image, 0, 0);

        xcb_image_destroy(xcb_image);
    }
    return pixelp;
}


int futer_flush(void) {
    if (!futer->screen) NOPE("no futer->screen?");
#ifdef FUTER_DEBUG_FLUSH_IS_SYNC
    debugprintf(D_DOPE "...injecting events into the X server...\n");
    xcb_aux_sync(_xcb_c);
#else
    xcb_flush(_xcb_c); /* in futer_flush() */
#endif
    return futer_check_xcb_error();
}

int futer_sync(void) {
    if (!futer->screen) NOPE("no futer->screen?");
    xcb_aux_sync(_xcb_c);
    return futer_check_xcb_error();
}

void futer_xcb_shutdown(void) {
    if (futer->screen && futer->screen->nwindows)
        for (int i = 0; i < futer->screen->nwindows; i++)
            futer->screen->windows[i]->window->v->destroy(
                futer->screen->windows[i]->window
            );

    if (futer->screen && futer->screen->xcb_errctx)
        xcb_errors_context_free(futer->screen->xcb_errctx);

    FUTER_SET_LCP(FUTER_LCP_XCB_DISCONNECTED);

    futer_xcb_state_set(FUTER_XCB_STATE_DISCONNECTED);

    if (futer->screen) xcb_disconnect(_xcb_c);
}
