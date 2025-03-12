#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "x11str.h"
#include "xcb.h"
#include "lut.h"

#define _XLUT16(_x) (xlut ? xlut->values[(uint16_t) _x] : _x)
#define _YLUT16(_y) (ylut ? ylut->values[(uint16_t) _y] : _y)

static xcb_point_t *_xcb_points;
static xcb_rectangle_t *_xcb_rectangles;
static xcb_segment_t *_xcb_segments;

static int _xcb_point_count, _xcb_rectangle_count, _xcb_segment_count;

static int _max_xcb_points;
static int _max_xcb_rectangles;
static int _max_xcb_segments;

#ifdef FUTER_DEBUG_CHECK_EVERY_DRAW_OP
static void _check_draw_op(void *owner, xcb_drawable_t xcb_drawable) {
    if (futer_sync()) {
        if (owner)
            errorprintf("xcb error drawing %s", FUPRINT(owner));
        else
            errorprintf("xcb error drawing to %d", xcb_drawable);
    }
}
#else
#define _check_draw_op(...)
#endif


void futer_draw_print_stats(void) {
    eprintf("\n -- drawing statistics\n\n");
    eprintf(" -- max points     %8d\n", _max_xcb_points);
    eprintf(" -- max rectangles %8d\n", _max_xcb_rectangles);
    eprintf(" -- max segments   %8d\n\n", _max_xcb_segments);
    eprintf(" -- %ld polylines with %ld points\n",
            futer->drawstats.polylines,
            futer->drawstats.polylinepoints);
    eprintf(" -- %ld polyfills with %ld points\n",
            futer->drawstats.polyfills,
            futer->drawstats.polyfillpoints);
    eprintf(" -- %ld polyrectangles consisting of %ld rectangles\n",
            futer->drawstats.polyrectangles,
            futer->drawstats.rectangles);
    eprintf(" -- %ld polysegments consisting of %ld segments\n",
            futer->drawstats.polysegments, futer->drawstats.segments);
}

static void futer_draw_allocate_xcb_structures(void) {
    _xcb_point_count     = FUTER_XCB_POINTS;
    _xcb_rectangle_count = FUTER_XCB_RECTANGLES;
    _xcb_segment_count   = FUTER_XCB_SEGMENTS;

    calloc_and_check(_xcb_points, _xcb_point_count,
                     sizeof(xcb_point_t));
    calloc_and_check(_xcb_rectangles, _xcb_rectangle_count,
                     sizeof(xcb_rectangle_t));
    calloc_and_check(_xcb_segments, _xcb_segment_count,
                     sizeof(xcb_segment_t));
}

static futer_errorstate_t
futer_draw_primitive(futer_primitive *primitivep,
                     xcb_drawable_t xcb_drawable, int16_t x, int16_t y,
                     futer_int16_lut_state *xlut,
                     futer_int16_lut_state *ylut, futer_pen_t pen) {
    futer_polysegment *polysegmentp;
    futer_polyfill *polyfillp;
    futer_polyline *polylinep;
    futer_polyrect *polyrectp;
    futer_copyarea *copyareap;

    if (!primitivep) {
        debugprintf(D_WTF "gap in primitive sequence\n");
        return FUTER_S_DRAWINFO_CORRUPTED;
    }

    if (!pen && !primitivep->pen) {
        debugprintf(D_WTF "primitive missing the pen\n");
        return FUTER_S_DRAWINFO_PEN_MISSING;
    }

    if (!_xcb_segments || !_xcb_rectangles || !_xcb_points)
        futer_draw_allocate_xcb_structures();

    switch (primitivep->futype) {
    case FUTYPE_COPYAREA:
#ifdef FUTER_DEBUG_COPYAREA
        debugprintf(D_PLZ
                    "copyarea: %dx%d from %d,%d @%d to %d,%d @%d\n",
                    cap->width, cap->height, cap->srcx, cap->srcy,
                    cap->src, x, y, xcb_drawable);
#endif

        copyareap = (futer_copyarea *) primitivep;
        if (copyareap->src)
            xcb_copy_area(futer->screen->xcb_conn, copyareap->src,
                          xcb_drawable, futer->screen->copyarea_gc,
                          copyareap->srcx, copyareap->srcy, x, y,
                          copyareap->width, copyareap->height);
        else {
            debugprintf(D_LOL "copyarea has no src\n");
            return FUTER_S_COPYAREA_SRC_MISSING;
        }
        INCDRAWSTAT(copyareas);
        break;
    case FUTYPE_POLYFILL:
        polyfillp = (futer_polyfill *) primitivep;

        for (int j = 0; j < polyfillp->npoints; j++) {
            if (j == _xcb_point_count)
                NOPE("increase FUTER_XCB_POINTS");

            _xcb_points[j].x = _XLUT16(polyfillp->points[j]->x) + x;
            _xcb_points[j].y = _YLUT16(polyfillp->points[j]->y) + y;

            if (j > _max_xcb_points)
                _max_xcb_points = j;
            INCDRAWSTAT(polyfillpoints);
        }
        xcb_fill_poly(futer->screen->xcb_conn, xcb_drawable,
                      pen ? pen : *polyfillp->pen,
                      XCB_POLY_SHAPE_COMPLEX, XCB_COORD_MODE_ORIGIN,
                      polyfillp->npoints, _xcb_points);
        INCDRAWSTAT(polyfills);
        break;
    case FUTYPE_POLYLINE:
        polylinep = (futer_polyline *) primitivep;

        for (int j = 0; j < polylinep->npoints; j++) {
            if (j == _xcb_point_count)
                NOPE("increase FUTER_XCB_POINTS");
            _xcb_points[j].x = _XLUT16(polylinep->points[j]->x) + x;
            _xcb_points[j].y = _YLUT16(polylinep->points[j]->y) + y;

            if (j > _max_xcb_points)
                _max_xcb_points = j;
            INCDRAWSTAT(polylinepoints);
        }
        xcb_poly_line(futer->screen->xcb_conn, XCB_COORD_MODE_ORIGIN,
                      xcb_drawable, pen ? pen : *polylinep->pen,
                      polylinep->npoints, _xcb_points);
        INCDRAWSTAT(polylines);
        break;
    case FUTYPE_POLYRECT:
        polyrectp = (futer_polyrect *) primitivep;

        for (int j = 0; j < polyrectp->nrects; j++) {
            if (j == _xcb_rectangle_count)
                NOPE("increase FUTER_XCB_RECTANGLES");
            _xcb_rectangles[j].x = _XLUT16(polyrectp->rects[j]->x) + x;
            _xcb_rectangles[j].y = _YLUT16(polyrectp->rects[j]->y) + y;
            _xcb_rectangles[j].width =
                _XLUT16(polyrectp->rects[j]->width);
            _xcb_rectangles[j].height =
                _YLUT16(polyrectp->rects[j]->height);

            if (j > _max_xcb_rectangles)
                _max_xcb_rectangles = j;
            INCDRAWSTAT(rectangles);
        }
        xcb_poly_rectangle(futer->screen->xcb_conn, xcb_drawable,
                           pen ? pen : *polyrectp->pen,
                           polyrectp->nrects, _xcb_rectangles);
        INCDRAWSTAT(polyrectangles);
        break;
    case FUTYPE_POLYSEGMENT:
        polysegmentp = (futer_polysegment *) primitivep;

        for (int j = 0; j < polysegmentp->nsegments; j++) {
            if (j == _xcb_segment_count) {
                reallocarray_and_check(_xcb_segments,
                                       (_xcb_segment_count *= 2),
                                       sizeof(xcb_segment_t));
                debugprintf(D_MEM "reallocated _xcb_segments to %d\n",
                            _xcb_segment_count);
            }

            _xcb_segments[j].x1 =
                _XLUT16(polysegmentp->segments[j]->x1) + x;
            _xcb_segments[j].y1 =
                _YLUT16(polysegmentp->segments[j]->y1) + y;
            _xcb_segments[j].x2 =
                _XLUT16(polysegmentp->segments[j]->x2) + x;
            _xcb_segments[j].y2 =
                _YLUT16(polysegmentp->segments[j]->y2) + y;

            if (j > _max_xcb_segments)
                _max_xcb_segments = j;
            INCDRAWSTAT(segments);
        }
        xcb_poly_segment(futer->screen->xcb_conn, xcb_drawable,
                         pen ? pen : *polysegmentp->pen,
                         polysegmentp->nsegments, _xcb_segments);
        INCDRAWSTAT(polysegments);
        break;
    default:
        debugprintf(D_WTF "unknown drawinfo primitive\n");
        return FUTER_S_UNKNOWN_PRIMITIVE;
    };

    return FUTER_S_NO_NEWS;
}

void futer_draw_drawinfo_on_xcb_drawable(futer_drawinfo *fdip,
                                         xcb_drawable_t xcb_drawable,
                                         int16_t xoff, int16_t yoff,
                                         futer_int16_lut_state *xlut,
                                         futer_int16_lut_state *ylut,
                                         futer_pen_t pen) {
    int16_t x, y;

    if (!xcb_drawable)
        debugprintf(D_WTF "no xcb_drawable\n");

#if 0
    if (fdip->flags & FUTER_DRAWINFO_CLEAR)    /* needs pen etc.... hard */
        futer_clear_xcb_drawable(fdp, xcb_drawable);
#endif

    x = 0 + xoff;
    y = 0 + yoff;

    if (fdip->error) {
        debugprintf(D_WTF "drawinfo in error state, won't draw: ");
        FUPRINL(fdip);
        return;
    }

    for (int n = 0; n < fdip->primitives->nprimitives; n++) {
        fdip->error |=
            futer_draw_primitive(fdip->primitives->primitives[n],
                                 xcb_drawable, x, y, xlut, ylut, pen);
        _check_draw_op(fdip, 0);
    }
}

void futer_draw_one_on_xcb_drawable(void *p,
                                    xcb_drawable_t xcb_drawable,
                                    futer_position_t *pp) {
    futer_drawable_t *fdp;
    int16_t x, y;

    _p_to_fdp;

    if (!xcb_drawable) {
        debugprintf(D_WTF "no xcb_drawable\n");
        fdp->state->error |= FUTER_S_XCB_DRAWABLE_MISSING;
        return;
    }

    if (fdp->_drawinfo->flags & FUTER_DRAWINFO_CLEAR)
        futer_clear(fdp, xcb_drawable);

    if (fdp->_drawinfo->flags & FUTER_DRAWINFO_USE_EFFECTIVE_XY) {
        x = pp->eff_x;
        y = pp->eff_y;
    } else {
        x = pp->x;
        y = pp->y;
    }

#ifdef FUTER_DEBUG_DRAWING
    char *strwhat;
    strwhat = FUPRINT(fdp);
    debugprintf(D_WTF "drawing: %s\n", strwhat);
    debugprintf(D_WTF "surface: %d, coordinates: %d, %d\n",
                xcb_drawable, x, y);

    free(strwhat);
#endif

    for (int n = 0; n < fdp->_drawinfo->primitives->nprimitives; n++) {
        futer_draw_primitive(fdp->_drawinfo->primitives->primitives[n],
                             xcb_drawable, x, y, NULL, NULL, 0);

        _check_draw_op(fdp, 0);
    }
}

void futer_clear_xcb_drawable_by_size(futer_size_t *szp,
                                      xcb_drawable_t xcb_drawable,
                                      futer_pen_t pen) {
    xcb_rectangle_t rect;

    FUCHECK(szp, FUTYPE_SIZE);

    rect.x      = 0;
    rect.y      = 0;
    rect.width  = szp->width;
    rect.height = szp->height;

    xcb_poly_fill_rectangle(futer->screen->xcb_conn, xcb_drawable, pen,
                            1, &rect);
    _check_draw_op(0, xcb_drawable);
}

/* clear the area occupied by *p on xcb_drawable. uses *p size and eff_xy. */
void futer_clear_xcb_drawable(void *p, xcb_drawable_t xcb_drawable) {
    xcb_rectangle_t rect;
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    FUCHECK_DRAWABLE(drawablep);

    futer_clear(p, xcb_drawable);

    return;

    rect.x      = drawablep->position->eff_x;
    rect.y      = drawablep->position->eff_y;
    rect.width  = drawablep->size->width;
    rect.height = drawablep->size->height;

    xcb_poly_fill_rectangle(
        futer->screen->xcb_conn, xcb_drawable,
        futer_gimme_pen((drawablep->traits & FUTER_TRAIT_DISPLAY_TEXT)
                            ? FUTER_COLPURP_TEXTBG
                            : FUTER_COLPURP_BG,
                        drawablep)[1],
        1, &rect);
    _check_draw_op(0, xcb_drawable);
}

/* works only with windows. clears the area from eff_xy to width x height. */
void futer_clear(void *p, xcb_drawable_t xcb_drawable) {
    xcb_rectangle_t rect;
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    FUCHECK_DRAWABLE(drawablep);

    if (drawablep->futype == FUTYPE_WINDOW) {
        xcb_clear_area(futer->screen->xcb_conn, 0, xcb_drawable,
                       drawablep->position->eff_x,
                       drawablep->position->eff_y,
                       drawablep->size->width, drawablep->size->height);
    } else {
        rect.x      = drawablep->position->eff_x;
        rect.y      = drawablep->position->eff_y;
        rect.width  = drawablep->size->width;
        rect.height = drawablep->size->height;

        xcb_poly_fill_rectangle(
            futer->screen->xcb_conn, xcb_drawable,
            futer_gimme_pen(
                (drawablep->traits & FUTER_TRAIT_DISPLAY_TEXT)
                    ? FUTER_COLPURP_TEXTBG
                    : FUTER_COLPURP_BG,
                drawablep)[1],
            1, &rect);
    }
    _check_draw_op(0, xcb_drawable);
}

xcb_pixmap_t futer_create_pixmap(uint16_t width, uint16_t height) {
    xcb_pixmap_t pixmap_id;
    xcb_rectangle_t rect = {0, 0, width, height};

    pixmap_id            = futer_get_xcb_id(futer, FUTER_XI_PIXMAP);

    xcb_create_pixmap(futer->screen->xcb_conn,
                      futer->screen->root_depth, pixmap_id,
                      futer->screen->xcb_screen->root, width, height);

    xcb_poly_fill_rectangle(futer->screen->xcb_conn, pixmap_id,
                            futer_gimme_pen(FUTER_COLPURP_BG, NULL)[1],
                            1, &rect);

    _check_draw_op(0, pixmap_id);
    return pixmap_id;
}

void futer_destroy_pixmap(xcb_pixmap_t pixmap_id) {
    xcb_free_pixmap(futer->screen->xcb_conn, pixmap_id);
    _check_draw_op(0, pixmap_id);
}

void futer_copy_area(xcb_drawable_t dst, xcb_drawable_t src,
                     futer_position_t *dstpos, futer_position_t *srcpos,
                     futer_size_t *fszp, int dst_eff, int src_eff) {
    int16_t dstx, dsty, srcx, srcy;
    FUCHECK(fszp, FUTYPE_SIZE);
    FUCHECK(dstpos, FUTYPE_POSITION);
    FUCHECK(srcpos, FUTYPE_POSITION);

    if (dst_eff) {
        dstx = dstpos->eff_x;
        dsty = dstpos->eff_y;
    } else {
        dstx = dstpos->x;
        dsty = dstpos->y;
    }

    if (src_eff) {
        srcx = srcpos->eff_x;
        srcy = srcpos->eff_y;
    } else {
        srcx = srcpos->x;
        srcy = srcpos->y;
    }

#ifdef FUTER_DEBUG_COPYAREA
    debugprintf(D_PLZ "copyarea %d,%d -> %d,%d sz %dx%d\n", srcx, srcy,
                dstx, dsty, fszp->width, fszp->height);
#endif

    xcb_copy_area(futer->screen->xcb_conn, src, dst,
                  futer->screen->copyarea_gc, srcx, srcy, dstx, dsty,
                  fszp->width, fszp->height);
    _check_draw_op(0, dst);
}
