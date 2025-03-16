#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "font.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"
#include "gfxbuf.h"

futer_gfxbuf_t *futer_gfxbuf_new(
    void *p, uint32_t width, uint32_t height, futer_bpp_t depth,
    futer_gfxbuf_type_t type, futer_gfxbuf_purpose_t purpose
) {
    futer_drawable_t *drawablep;
    futer_gfxbuf_t *gfxbufp;

    _p_to_drawablep;

    calloc_and_check(gfxbufp, 1, sizeof(futer_gfxbuf_t));

    OF_FUTYPE(gfxbufp, FUTYPE_GFXBUF);

    gfxbufp->owner   = drawablep;
    gfxbufp->width   = width;
    gfxbufp->height  = height;
    gfxbufp->depth   = depth;

    gfxbufp->type    = type;
    gfxbufp->purpose = purpose;

    switch (type) {
    case FUTER_GFXBUF_XCB:
        gfxbufp->xcb = futer_gfxbuf_xcb_new(gfxbufp);
        gfxbufp->v   = gfxbufp->xcb->v;
        break;
    default:
        NOPE("unsupported gfx buf type");
        break;
    }

    gfxbufp->state = FUTER_GFXBUF_S_READY;

    return gfxbufp;
}
