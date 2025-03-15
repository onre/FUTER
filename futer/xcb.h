#pragma once

#include "futer.h"
#include "lut.h"

#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>
#include <xcb/xcb_aux.h>
#include <xcb/xcb_icccm.h>
#include <xcb/xcb_image.h>
#include <xcb/xcb_errors.h>
#include <xcb/xproto.h>

#define FUTER_XCB_WINDOW_DEFAULT_EVENT_MASK                           \
    (XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_BUTTON_RELEASE          \
     | XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_STRUCTURE_NOTIFY  \
     | XCB_EVENT_MASK_RESIZE_REDIRECT | XCB_EVENT_MASK_POINTER_MOTION \
     | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE)

#define FUTER_XCB_PLANE_MASK_ALL (uint32_t) (~0UL)

#define _xcb_c                   futer->screen->xcb_conn

#ifdef FUTER_DEBUG_CHECK_EVERY_DRAW_OP
#define _check_draw_op(__owner, __xcb_drawable)    \
    do {                                           \
        if (futer_sync()) {                        \
            if (__owner)                           \
                errorprintf(                       \
                    "%s: xcb error drawing %s",    \
                    __FUNCTION__,                  \
                    FUPRINT(__owner)               \
                );                                 \
            else                                   \
                errorprintf(                       \
                    "%s: xcb error drawing to %d", \
                    __FUNCTION__,                  \
                    __xcb_drawable                 \
                );                                 \
        }                                          \
    } while (0)
#else
#define _check_draw_op(...)
#endif

int futer_thread_xcbevent_run(void *arg);
uint32_t futer_get_xcb_id(void *owner, futer_xcb_id_usage_enum usage);
futer_xcb_id_t *futer_get_xcb_id_owner(uint32_t xcb_id);
void futer_palette_gc_init(
    futer_palette_t *palette, futer_window_t *fwp
);

futer_palette_entry_t *
futer_palette_check_gcs(futer_palette_entry_t *entryp);
futer_palette_entry_t *futer_palette_get_entry_by_index(
    const futer_palette_t *palette, uint16_t paletteindex
);
void futer_xcb_init(void);
/* use for non-windows */
void futer_clear_xcb_drawable_by_size(
    futer_size_t *szp, xcb_drawable_t xcb_drawable, futer_pen_t pen
);
void futer_clear_xcb_drawable(void *p, xcb_drawable_t xcb_drawable);
/* use for windows */
void futer_clear(void *p, xcb_drawable_t xcb_drawable);
futer_window_t *futer_get_window_by_xcb_id(xcb_window_t wid);
void futer_draw_drawinfo_on_xcb_drawable(
    futer_drawinfo_t *fdip, xcb_drawable_t xcb_drawable, int16_t xoff,
    int16_t yoff, futer_int16_lut_state *xlut,
    futer_int16_lut_state *ylut, futer_pen_t pen
);
char *futer_get_xcb_id_str(uint32_t xcb_id);

void futer_xcb_shutdown(void);
void futer_draw_print_stats(void);

void futer_xcb_wait_for_connection(void);
futer_xcb_state_t futer_xcb_state_set(futer_xcb_state_t);
futer_xcb_state_t futer_xcb_state_get(void);
