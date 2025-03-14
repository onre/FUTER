#include "futer.h"
#include "futypes.h"
#include "fucros.h"

futer_copyarea_t *futer_copyarea_new(
    int32_t srcx, int32_t srcy, int32_t dstx, int32_t dsty,
    uint32_t width, uint32_t height, futer_gfxbuf_t *src
) {
    futer_copyarea_t *fcap;

    calloc_and_check(fcap, 1, sizeof(futer_copyarea_t));

    OF_FUTYPE(fcap, FUTYPE_COPYAREA);

    fcap->srcx   = srcx;
    fcap->srcy   = srcy;

    fcap->dstx   = dstx;
    fcap->dsty   = dsty;

    fcap->pen    = &futer->screen->copyarea_gc;

    fcap->width  = width;
    fcap->height = height;

    fcap->src    = src;

    return fcap;
}
