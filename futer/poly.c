#include "futer.h"
#include "os.h"
#include "hershey.h"
#include "fucros.h"

/**
 * returns a polyline with npoints points allocated.
 */
futer_polyline *futer_polyline_new(size_t npoints) {
    futer_polyline *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyline));
    calloc_and_check(ret->points, npoints, sizeof(futer_point *));

    OF_FUTYPE(ret, FUTYPE_POLYLINE);

    ret->apoints = npoints;

    return ret;
}

void futer_polyline_add_point(futer_polyline *plp, int16_t x,
                              int16_t y) {
    FUCHECK(plp, FUTYPE_POLYLINE);

    if (plp->npoints == plp->apoints)
        reallocarray_and_check(plp->points, (plp->apoints *= 2),
                               sizeof(futer_point *));

    plp->points[plp->npoints] = futer_point_new(x, y);
    plp->npoints++;
}

void futer_polyfill_add_point(futer_polyfill *pfp, int16_t x,
                              int16_t y) {
    FUCHECK(pfp, FUTYPE_POLYFILL);

    if (pfp->npoints == pfp->apoints)
        reallocarray_and_check(pfp->points, (pfp->apoints *= 2),
                               sizeof(futer_point *));

    pfp->points[pfp->npoints] = futer_point_new(x, y);
    pfp->npoints++;
}

void futer_polylines_join(futer_polyline **dst, futer_polyline **src) {
    futer_polyline **dstp, **srcp;
    size_t dstppcnt, srcppcnt;

    dstppcnt = srcppcnt = 0;

    dstp                = dst;
    srcp                = src;

    while (*dstp)
        dstp++;

    dstppcnt = dstp - dst;

    while (*srcp)
        srcp++;

    srcppcnt = srcp - src;

    reallocarray_and_check(dst, srcppcnt + dstppcnt,
                           sizeof(futer_polyline *));

    dstp = dst + dstppcnt;

    srcp = src;

    while (*srcp) {
        *dstp = futer_polyline_new((*srcp)->npoints);
        for (size_t i = 0; i < (*srcp)->npoints; i++)
            futer_polyline_add_point((*dstp), (*srcp)->points[i]->x,
                                     (*srcp)->points[i]->y);
        srcp++;
        dstp++;
    }
}

futer_polyline **futer_polylines_copy(futer_polyline **src, size_t n) {
    futer_polyline **ret;

    calloc_and_check(ret, n, sizeof(futer_polyline *));

    for (int i = 0; i < n; i++) {
        ret[i] = futer_polyline_new(src[i]->npoints);
        for (size_t j = 0; j < src[i]->npoints; j++)
            futer_polyline_add_point(ret[i], src[i]->points[j]->x,
                                     src[i]->points[j]->y);
    }
    return ret;
}


/**
 * returns a polyfill with npoints points allocated.
 */
futer_polyfill *futer_polyfill_new(size_t npoints) {
    futer_polyfill *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyfill));
    calloc_and_check(ret->points, npoints, sizeof(futer_point *));

    OF_FUTYPE(ret, FUTYPE_POLYFILL);

    ret->apoints = npoints;

    return ret;
}

futer_rect *futer_rect_new(int16_t x, int16_t y, uint16_t width,
                           uint16_t height) {
    futer_rect *ret;

    calloc_and_check(ret, 1, sizeof(futer_rect));

    ret->x      = x;
    ret->y      = y;
    ret->width  = width;
    ret->height = height;

    return ret;
}

void futer_polyrect_add_new_rect(futer_polyrect *prp, int16_t x,
                                 int16_t y, uint16_t width,
                                 uint16_t height) {
    futer_rect *rect;

    rect = futer_rect_new(x, y, width, height);

    if (prp->nrects == prp->arects)
        reallocarray_and_check(prp->rects, (prp->arects *= 2),
                               sizeof(futer_rect *));

    prp->rects[prp->nrects] = rect;
    prp->nrects++;
}

futer_polyrect *futer_polyrect_new(size_t nrects) {
    futer_polyrect *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyrect));
    calloc_and_check(ret->rects, nrects, sizeof(futer_rect *));

    OF_FUTYPE(ret, FUTYPE_POLYRECT);
    ret->arects = nrects;

    return ret;
}

void futer_scale_polylines(futer_polyline **plp, uint8_t factor,
                           size_t n) {
    for (int pli = 0; pli < n; pli++) {
        for (int i = 0; i < plp[pli]->npoints; i++) {
            plp[pli]->points[i]->x *= factor / FUTER_BASE_FACTOR;
            plp[pli]->points[i]->y *= factor / FUTER_BASE_FACTOR;
        }
    }
}

void futer_move_polylines(futer_polyline **plp, futer_offset *off,
                          size_t n) {
    for (int pli = 0; pli < n; pli++) {
        for (int i = 0; i < plp[pli]->npoints; i++) {
            plp[pli]->points[i]->x += off->xoff;
            plp[pli]->points[i]->y += off->yoff;
        }
    }
}

futer_segment *futer_segment_new(uint16_t x1, uint16_t y1, uint16_t x2,
                                 uint16_t y2) {
    futer_segment *ret;

    calloc_and_check(ret, 1, sizeof(futer_segment));

    ret->x1 = x1;
    ret->y1 = y1;
    ret->x2 = x2;
    ret->y2 = y2;

    return ret;
}

void futer_polysegment_add_new_segment(futer_polysegment *prp,
                                       uint16_t x1, uint16_t y1,
                                       uint16_t x2, uint16_t y2) {
    futer_segment *segment;

    segment = futer_segment_new(x1, y1, x2, y2);

    if (prp->nsegments == prp->asegments)
        reallocarray_and_check(prp->segments, (prp->asegments *= 2),
                               sizeof(futer_segment *));

    prp->segments[prp->nsegments] = segment;
    prp->nsegments++;
}

futer_polysegment *futer_polysegment_new(size_t nsegments) {
    futer_polysegment *ret;

    calloc_and_check(ret, 1, sizeof(futer_polysegment));
    calloc_and_check(ret->segments, nsegments, sizeof(futer_segment *));

    OF_FUTYPE(ret, FUTYPE_POLYSEGMENT);
    ret->asegments = nsegments;

    return ret;
}
