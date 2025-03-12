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

#define FUTER_XCB_PLANE_MASK_ALL (uint32_t) (~0UL)

int futer_thread_xcbevent_run(void *arg);
uint32_t futer_get_xcb_id(void *owner, futer_xcb_id_usage_enum usage);
futer_xcb_id_t *futer_get_xcb_id_owner(uint32_t xcb_id);
void futer_palette_gc_init(futer_palette_t *palette, futer_window *fwp);

futer_palette_entry_t *
futer_palette_check_gcs(futer_palette_entry_t *entryp);
futer_palette_entry_t *
futer_palette_get_entry_by_index(const futer_palette_t *palette,
                                 uint16_t paletteindex);
void futer_xcb_init(void);
/* use for non-windows */
void futer_clear_xcb_drawable_by_size(futer_size_t *szp,
                                      xcb_drawable_t xcb_drawable,
                                      futer_pen_t pen);
void futer_clear_xcb_drawable(void *p, xcb_drawable_t xcb_drawable);
/* use for windows */
void futer_clear(void *p, xcb_drawable_t xcb_drawable);
futer_window *futer_get_window_by_xcb_id(xcb_window_t wid);
void futer_send_event_to_window_by_xcb_id(xcb_window_t xcb_id,
                                          futer_drawstate_t drawstate,
                                          futer_event_type evtype,
                                          void *data);
void futer_draw_drawinfo_on_xcb_drawable(futer_drawinfo *fdip,
                                         xcb_drawable_t xcb_drawable,
                                         int16_t xoff, int16_t yoff,
                                         futer_int16_lut_state *xlut,
                                         futer_int16_lut_state *ylut,
                                         futer_pen_t pen);
char *futer_get_xcb_id_str(uint32_t xcb_id);

void futer_xcb_shutdown(void);
