#include "futer.h"
#include "os.h"
#include "hershey.h"
#include "fucros.h"

/**
 * returns a polyline with npoints points allocated.
 */
futer_polyline_t *futer_polyline_new(size_t npoints) {
    futer_polyline_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyline_t));
    calloc_and_check(ret->points, npoints, sizeof(futer_point *));

    OF_FUTYPE(ret, FUTYPE_POLYLINE);

    ret->apoints    = npoints;
    ret->rgb        = futer_gimme_rgb(FUTER_COLPURP_FG, NULL);
    ret->line_width = 1;

    return ret;
}

void futer_polyline_add_point(
    futer_polyline_t *polylinep, int32_t x, int32_t y
) {
    FUCHECK(polylinep, FUTYPE_POLYLINE);

    if (polylinep->npoints == polylinep->apoints)
        reallocarray_and_check(
            polylinep->points,
            (polylinep->apoints *= 2),
            sizeof(futer_point *)
        );

    polylinep->points[polylinep->npoints] = futer_point_new(x, y);
    polylinep->npoints++;
}

void futer_polyfill_add_point(
    futer_polyfill_t *pfp, int32_t x, int32_t y
) {
    FUCHECK(pfp, FUTYPE_POLYFILL);

    if (pfp->npoints == pfp->apoints)
        reallocarray_and_check(
            pfp->points, (pfp->apoints *= 2), sizeof(futer_point *)
        );

    pfp->points[pfp->npoints] = futer_point_new(x, y);
    pfp->npoints++;
}

void futer_polylines_join(
    futer_polyline_t **dst, futer_polyline_t **src
) {
    futer_polyline_t **dstp, **srcp;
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

    reallocarray_and_check(
        dst, srcppcnt + dstppcnt, sizeof(futer_polyline_t *)
    );

    dstp = dst + dstppcnt;

    srcp = src;

    while (*srcp) {
        *dstp = futer_polyline_new((*srcp)->npoints);
        for (size_t i = 0; i < (*srcp)->npoints; i++)
            futer_polyline_add_point(
                (*dstp), (*srcp)->points[i]->x, (*srcp)->points[i]->y
            );
        srcp++;
        dstp++;
    }
}

futer_polyline_t *futer_polyline_copy(futer_polyline_t *src) {
    futer_polyline_t *ret;

    ret = futer_polyline_new(src->npoints);

    for (size_t j = 0; j < src->npoints; j++)
        futer_polyline_add_point(
            ret, src->points[j]->x, src->points[j]->y
        );

    ret->rgb        = src->rgb;
    ret->line_width = src->line_width;

    return ret;
}

futer_polyfill_t *futer_polyfill_copy(futer_polyfill_t *src) {
    futer_polyfill_t *ret;

    ret = futer_polyfill_new(src->npoints);

    for (size_t j = 0; j < src->npoints; j++)
        futer_polyfill_add_point(
            ret, src->points[j]->x, src->points[j]->y
        );

    ret->rgb        = src->rgb;
    ret->line_width = src->line_width;

    return ret;
}


/**
 * returns a polyfill with npoints points allocated.
 */
futer_polyfill_t *futer_polyfill_new(size_t npoints) {
    futer_polyfill_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyfill_t));
    calloc_and_check(ret->points, npoints, sizeof(futer_point *));

    OF_FUTYPE(ret, FUTYPE_POLYFILL);

    ret->apoints    = npoints;
    ret->rgb        = futer_gimme_rgb(FUTER_COLPURP_FG, NULL);
    ret->line_width = 1;

    return ret;
}

futer_rect_t *
futer_rect_new(int32_t x, int32_t y, uint32_t width, uint32_t height) {
    futer_rect_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_rect_t));

    ret->x      = x;
    ret->y      = y;
    ret->width  = width;
    ret->height = height;

    return ret;
}

void futer_polyrect_add_new_rect(
    futer_polyrect_t *polyrectp, int32_t x, int32_t y, uint32_t width,
    uint32_t height
) {
    futer_rect_t *rect;

    rect = futer_rect_new(x, y, width, height);

    if (polyrectp->nrects == polyrectp->arects)
        reallocarray_and_check(
            polyrectp->rects,
            (polyrectp->arects *= 2),
            sizeof(futer_rect_t *)
        );

    polyrectp->rects[polyrectp->nrects] = rect;
    polyrectp->nrects++;
}

futer_polyrect_t *futer_polyrect_new(size_t nrects) {
    futer_polyrect_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyrect_t));
    calloc_and_check(ret->rects, nrects, sizeof(futer_rect_t *));

    OF_FUTYPE(ret, FUTYPE_POLYRECT);
    ret->arects     = nrects;
    ret->rgb        = futer_gimme_rgb(FUTER_COLPURP_FG, NULL);
    ret->line_width = 1;

    return ret;
}

futer_polyrect_t *futer_polyrect_copy(futer_polyrect_t *srcp) {
    futer_polyrect_t *polyrectp;

    polyrectp = futer_polyrect_new(srcp->nrects);

    for (int i = 0; i < srcp->nrects; i++)
        futer_polyrect_add_new_rect(
            polyrectp,
            srcp->rects[i]->x,
            srcp->rects[i]->y,
            srcp->rects[i]->width,
            srcp->rects[i]->height
        );

    polyrectp->rgb        = srcp->rgb;
    polyrectp->line_width = srcp->line_width;

    return polyrectp;
}
futer_segment_t *
futer_segment_new(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    futer_segment_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_segment_t));

    ret->x1 = x1;
    ret->y1 = y1;
    ret->x2 = x2;
    ret->y2 = y2;

    return ret;
}

void futer_polysegment_add_segment(
    futer_polysegment_t *polysegmentp, int32_t x1, int32_t y1,
    int32_t x2, int32_t y2
) {
    futer_segment_t *segment;

    segment = futer_segment_new(x1, y1, x2, y2);

    if (polysegmentp->nsegments == polysegmentp->asegments)
        reallocarray_and_check(
            polysegmentp->segments,
            (polysegmentp->asegments *= 2),
            sizeof(futer_segment_t *)
        );

    polysegmentp->segments[polysegmentp->nsegments] = segment;
    polysegmentp->nsegments++;
}

void futer_polysegment_add_segment_at_index(
    futer_polysegment_t *polysegmentp, size_t index, int32_t x1,
    int32_t y1, int32_t x2, int32_t y2
) {
    futer_segment_t *segment;

    segment = futer_segment_new(x1, y1, x2, y2);

    if (index >= polysegmentp->asegments)
        reallocarray_and_check(
            polysegmentp->segments,
            (polysegmentp->asegments += index),
            sizeof(futer_segment_t *)
        );

    polysegmentp->segments[index] = segment;
    if (index > polysegmentp->nsegments)
        polysegmentp->nsegments = index;
}

futer_polysegment_t *futer_polysegment_new(size_t nsegments) {
    futer_polysegment_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_polysegment_t));
    calloc_and_check(
        ret->segments, nsegments, sizeof(futer_segment_t *)
    );

    OF_FUTYPE(ret, FUTYPE_POLYSEGMENT);
    ret->asegments  = nsegments;
    ret->rgb        = futer_gimme_rgb(FUTER_COLPURP_FG, NULL);
    ret->line_width = 1;

    return ret;
}

/**
 * join polysegment b contents into polysegment a by deep copying them
 * @param futer_polysegment_t *a the destination
 * @param futer_polysegment_t *b the source
 */
void futer_polysegment_extend(
    futer_polysegment_t *a, futer_polysegment_t *b
) {
    OF_FUTYPE(a, FUTYPE_POLYSEGMENT);
    OF_FUTYPE(b, FUTYPE_POLYSEGMENT);

    for (int i = 0; i < b->nsegments; i++)
        futer_polysegment_add_segment(
            a,
            b->segments[i]->x1,
            b->segments[i]->y1,
            b->segments[i]->x2,
            b->segments[i]->y2
        );
}

futer_polysegment_t *futer_polysegment_copy(futer_polysegment_t *srcp) {
    futer_polysegment_t *polysegmentp;

    polysegmentp = futer_polysegment_new(srcp->nsegments);

    for (int i = 0; i < srcp->nsegments; i++)
        futer_polysegment_add_segment(
            polysegmentp,
            srcp->segments[i]->x1,
            srcp->segments[i]->y1,
            srcp->segments[i]->x2,
            srcp->segments[i]->y2
        );

    polysegmentp->rgb        = srcp->rgb;
    polysegmentp->line_width = srcp->line_width;

    return polysegmentp;
}

/* sus af, don't use
 */
void futer_scale_polylines(
    futer_polyline_t **polylinepp, uint8_t factor, size_t n
) {
    for (int pli = 0; pli < n; pli++) {
        for (int i = 0; i < polylinepp[pli]->npoints; i++) {
            polylinepp[pli]->points[i]->x *= factor / FUTER_BASE_FACTOR;
            polylinepp[pli]->points[i]->y *= factor / FUTER_BASE_FACTOR;
        }
    }
}

/* sus af, don't use
 */
void futer_move_polylines(
    futer_polyline_t **polylinepp, futer_offset_t *off, size_t n
) {
    for (int pli = 0; pli < n; pli++) {
        for (int i = 0; i < polylinepp[pli]->npoints; i++) {
            polylinepp[pli]->points[i]->x += off->xoff;
            polylinepp[pli]->points[i]->y += off->yoff;
        }
    }
}

/* sus af, don't use
 */
futer_polyline_t **
futer_polylines_copy(futer_polyline_t **src, size_t n) {
    futer_polyline_t **ret;

    calloc_and_check(ret, n, sizeof(futer_polyline_t *));

    for (int i = 0; i < n; i++) {
        ret[i] = futer_polyline_new(src[i]->npoints);
        for (size_t j = 0; j < src[i]->npoints; j++)
            futer_polyline_add_point(
                ret[i], src[i]->points[j]->x, src[i]->points[j]->y
            );
    }

    return ret;
}

void futer_polyline_destroy(futer_polyline_t *polylinep) {
    FUCHECK(polylinep, FUTYPE_POLYLINE);

    for (int i = 0; i < polylinep->npoints; i++)
        free(polylinep->points[i]);
    free(polylinep->points);
    free(polylinep);
}

void futer_polyfill_destroy(futer_polyfill_t *polyfillp) {
    FUCHECK(polyfillp, FUTYPE_POLYFILL);

    for (int i = 0; i < polyfillp->npoints; i++)
        free(polyfillp->points[i]);
    free(polyfillp->points);
    free(polyfillp);
}

void futer_polyrect_destroy(futer_polyrect_t *polyrectp) {
    FUCHECK(polyrectp, FUTYPE_POLYRECT);

    for (int i = 0; i < polyrectp->nrects; i++)
        free(polyrectp->rects[i]);
    free(polyrectp->rects);
    free(polyrectp);
}

/**
 * clears the segment list, not freeing the segments.
 */
void futer_polysegment_clear(futer_polysegment_t *polysegmentp) {
    FUCHECK(polysegmentp, FUTYPE_POLYSEGMENT);

    memset(
        polysegmentp->segments,
        0,
        polysegmentp->asegments * sizeof(futer_segment_t *)
    );

    polysegmentp->nsegments = 0;
}

/**
 * frees the segments of the polysegment and sets nsegments to zero.
 */
void futer_polysegment_destroy_segments(
    futer_polysegment_t *polysegmentp
) {
    FUCHECK(polysegmentp, FUTYPE_POLYSEGMENT);

    for (int i = 0; i < polysegmentp->nsegments; i++)
        free(polysegmentp->segments[i]);
    polysegmentp->nsegments = 0;
}

/**
 * destroys the polysegment and the pointer list, not touching the segments.
 */
void futer_polysegment_destroy(futer_polysegment_t *polysegmentp) {
    FUCHECK(polysegmentp, FUTYPE_POLYSEGMENT);

    free(polysegmentp->segments);
    free(polysegmentp);
}
