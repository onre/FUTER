#pragma once

#include "futypes.h"
#include "transmogrify.h"

typedef enum futer_gfxbuf_type {
    FUTER_GFXBUF_XCB,
} futer_gfxbuf_type_t;

typedef enum futer_gfxbuf_purpose {
    FUTER_GFXBUF_PURPOSE_FRONT,
    FUTER_GFXBUF_PURPOSE_BACK,
    FUTER_GFXBUF_PURPOSE_SCRATCHPAD,
    FUTER_GFXBUF_PURPOSE_MASK,
    FUTER_GFXBUF_PURPOSE_WINDOW,
} futer_gfxbuf_purpose_t;

typedef enum futer_gfxbuf_xcb_type {
    FUTER_GFXBUF_XCB_PIXMAP,
    FUTER_GFXBUF_XCB_WINDOW,
    FUTER_GFXBUF_XCB_MASK
} futer_gfxbuf_xcb_type_t;

typedef struct futer_gfxbuf_vtable {
    /* clear the whole graphics buffer
     * @param futer_gfxbuf_t *gfxbufp the buffer
     */
    futer_gfxbuf_t *(*clear)(futer_gfxbuf_t *gfxbufp);
    /* clear a part of the graphics buffer
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param int32_t x x coordinate
     * @param int32_t y y coordinate
     * @param uint32_t width width
     * @param uint32_t height height
     */
    futer_gfxbuf_t *(*clear_area)(
        futer_gfxbuf_t *gfxbufp, int32_t x, int32_t y, uint32_t width,
        uint32_t height
    );
    /* copy pixels from another graphics buffer to this one
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param futer_gfxbuf_t *srcbufp the source buffer
     * @param int32_t srcx source x
     * @param int32_t srcy source y
     * @param int32_t dstx destination x
     * @param int32_t dsty destination y
     * @param uint32_t width width
     * @param uint32_t height height
     */
    futer_gfxbuf_t *(*copy_area)(
        futer_gfxbuf_t *gfxbufp, futer_gfxbuf_t *srcbuf, int32_t srcx,
        int32_t srcy, int32_t dstx, int32_t dsty, uint32_t width,
        uint32_t height
    );
#if 0
    /* set the colour of the graphics buffer's pen
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param futer_palette_entry_t *entryp the palette entry
     * @returns futer_gfxbuf_t *
     */
    futer_gfxbuf_t *(*set_draw_colour)(
        futer_gfxbuf_t *gfxbufp, futer_palette_entry_t *entryp
    );
#endif
    /* set the colour of the graphics buffer's pen
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param futer_rgb_t rgb r, g and b in low 24 bits
     * @returns futer_gfxbuf_t *
     */
    futer_gfxbuf_t *(*set_draw_colour)(
        futer_gfxbuf_t *gfxbufp, futer_rgb_t rgb
    );
    /* set the backgroud colour for clearing
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param futer_rgb_t rgb r, g and b in low 24 bits
     * @returns futer_gfxbuf_t *
     */
    futer_gfxbuf_t *(*set_bg_colour)(
        futer_gfxbuf_t *gfxbufp, futer_rgb_t rgb
    );
    /* set the line weight of the graphics buffer's pen
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param uint8_t weight the line weight in px
     * @returns futer_gfxbuf_t *
     */
    futer_gfxbuf_t *(*set_line_width)(
        futer_gfxbuf_t *gfxbufp, uint8_t weight
    );
    /* draw a drawinfo's contents on a graphics buffer
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @param futer_drawinfo *dip the drawinfo
     * @param futer_transmogrifier_chain_t *chainp the transmogrifier chain to apply
     * @returns futer_gfxbuf_t *
     */
    futer_gfxbuf_t *(*draw)(
        futer_gfxbuf_t *gfxbufp, futer_drawinfo_t *drawinfo,
        futer_transmogrifier_chain_t *chainp
    );
    /* destroy a graphics buffer, freeing related resources
     * @param futer_gfxbuf_t *gfxbufp the buffer
     * @returns void
     */
    void (*destroy)(futer_gfxbuf_t *gfxbufp);
} futer_gfxbuf_vtable_t;

typedef struct futer_gfxbuf_xcb {
    futer_gfxbuf_xcb_type_t type;
    xcb_drawable_t drawable;

    xcb_gcontext_t *copy_gc;

    xcb_gcontext_t draw_gc;
    xcb_gcontext_t clear_gc;

    futer_gfxbuf_vtable_t *v;
} futer_gfxbuf_xcb_t;

typedef enum futer_gfxbuf_state {
    FUTER_GFXBUF_S_UNINITIALIZED,
    FUTER_GFXBUF_S_READY,
    FUTER_GFXBUF_S_NULL_DRAWINFO,
    FUTER_GFXBUF_S_DRAWINFO_ERROR,
} futer_gfxbuf_state_t;

typedef struct futer_gfxbuf {
    FU_TYPED;

    futer_drawable_t *owner;

    futer_gfxbuf_type_t type;
    futer_gfxbuf_purpose_t purpose;

    uint32_t width;
    uint32_t height;

    futer_bpp_t depth;

    futer_gfxbuf_state_t state;

    futer_gfxbuf_xcb_t *xcb;

    futer_gfxbuf_vtable_t *v;
} futer_gfxbuf_t;

/**
 * gfxbuf_xcb.c
 */
futer_gfxbuf_xcb_t *futer_gfxbuf_xcb_new(futer_gfxbuf_t *gfxbufp);

/**
 * gfxbuf.c
 */
futer_gfxbuf_t *futer_gfxbuf_new(
    void *p, uint32_t width, uint32_t height, futer_bpp_t depth,
    futer_gfxbuf_type_t type, futer_gfxbuf_purpose_t purpose
);
void futer_gfxbuf_copy_area(
    futer_gfxbuf_t *src, futer_gfxbuf_t *dst, futer_position_t *srcpos,
    futer_position_t *dstpos, futer_size_t *sizep, int use_dst_eff_xy,
    int use_src_eff_xy
);
