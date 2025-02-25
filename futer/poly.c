#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"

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
        reallocarray_and_check(plp, (plp->apoints *= 2),
                               sizeof(futer_point *));

    plp->points[plp->npoints] = futer_point_new(x, y);
    plp->npoints++;
}

void futer_polyfill_add_point(futer_polyfill *pfp, int16_t x,
                              int16_t y) {
    FUCHECK(pfp, FUTYPE_POLYFILL);

    if (pfp->npoints == pfp->apoints)
        reallocarray_and_check(pfp, (pfp->apoints *= 2),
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

futer_polyrect *futer_polyrect_new(size_t nrects) {
    futer_polyrect *ret;

    calloc_and_check(ret, 1, sizeof(futer_polyrect));
    calloc_and_check(ret->rects, nrects, sizeof(futer_rect *));

    OF_FUTYPE(ret, FUTYPE_POLYRECT);
    ret->arects = nrects;

    return ret;
}

void futer_move_polylines(futer_polyline **plp, futer_offset *off) {
    futer_polyline **plpp;

    plpp = plp;

    while (*plpp) {
        for (int i = 0; i < (*plpp)->npoints; i++) {
            (*plpp)->points[i]->x += off->xoff;
            (*plpp)->points[i]->y += off->yoff;
        }
        plpp++;
    }
}
