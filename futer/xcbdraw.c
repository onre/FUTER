#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "x11str.h"
#include "xcb.h"
#include "lut.h"

#define _XLUT16(_x) (xlut ? xlut->values[(uint16_t) _x] : _x)
#define _YLUT16(_x) (ylut ? ylut->values[(uint16_t) _x] : _x)

#if 0
/* TODO: allocate once etc */
static xcb_point_t **xcb_points;
static xcb_rectangle_t **xcb_rectangles;
static xcb_segment_t **xcb_segments;
#endif

void futer_draw_drawinfo_on_xcb_drawable(futer_drawinfo *fdip,
                                         xcb_drawable_t xcb_drawable,
                                         int16_t xoff, int16_t yoff,
                                         futer_int16_lut_state *xlut,
                                         futer_int16_lut_state *ylut,
                                         futer_pen_t pen) {
    xcb_point_t tline[1024];
    xcb_rectangle_t trect[1024];
    xcb_segment_t tsegment[1024];

    futer_polyfill *pfp;
    futer_polyline *plp;
    futer_polyrect *prp;
    futer_polysegment *psgp;
    futer_copyarea *cap;
    int16_t x, y;

    if (!xcb_drawable)
        debugprintf(D_WTF "no xcb_drawable\n");

#if 0

    /* needs pen etc.... hard */
    if (fdip->flags & FUTER_DRAWINFO_CLEAR)
        futer_clear_xcb_drawable(fdp, xcb_drawable);
#endif

    x = 0 + xoff;
    y = 0 + yoff;

    for (int n = 0; n < fdip->primitives->nprimitives; n++) {
        if (!fdip->primitives->primitives[n])
            NOPE("primitive gone");

        if (!(futer_primitive *) fdip->primitives->primitives[n]->pen)
            NOPE("you forgot the pen!");

        switch (fdip->primitives->primitives[n]->futype) {
        case FUTYPE_COPYAREA:
            cap = (futer_copyarea *) fdip->primitives->primitives[n];
            xcb_copy_area(futer->screen->xcb_conn, cap->src,
                          xcb_drawable, futer->screen->copyarea_gc,
                          cap->srcx, cap->srcy, x, y, cap->width,
                          cap->height);

            break;
        case FUTYPE_POLYFILL:
            pfp = (futer_polyfill *) fdip->primitives->primitives[n];

            for (int j = 0; j < pfp->npoints; j++) {
                tline[j].x = _XLUT16(pfp->points[j]->x) + x;
                tline[j].y = _YLUT16(pfp->points[j]->y) + y;
            }
            xcb_fill_poly(futer->screen->xcb_conn, xcb_drawable,
                          pen ? pen : *pfp->pen, XCB_POLY_SHAPE_COMPLEX,
                          XCB_COORD_MODE_ORIGIN, pfp->npoints, tline);

            break;
        case FUTYPE_POLYLINE:
            plp = (futer_polyline *) fdip->primitives->primitives[n];

            for (int j = 0; j < plp->npoints; j++) {
                tline[j].x = _XLUT16(plp->points[j]->x) + x;
                tline[j].y = _YLUT16(plp->points[j]->y) + y;
            }
            xcb_poly_line(futer->screen->xcb_conn,
                          XCB_COORD_MODE_ORIGIN, xcb_drawable,
                          pen ? pen : *plp->pen, plp->npoints, tline);

            break;
        case FUTYPE_POLYRECT:
            prp = (futer_polyrect *) fdip->primitives->primitives[n];

            for (int j = 0; j < prp->nrects; j++) {
                trect[j].x      = _XLUT16(prp->rects[j]->x) + x;
                trect[j].y      = _YLUT16(prp->rects[j]->y) + y;
                trect[j].width  = _XLUT16(prp->rects[j]->width);
                trect[j].height = _YLUT16(prp->rects[j]->height);
            }
            xcb_poly_rectangle(futer->screen->xcb_conn, xcb_drawable,
                               pen ? pen : *prp->pen, prp->nrects,
                               trect);

            break;
        case FUTYPE_POLYSEGMENT:
            psgp =
                (futer_polysegment *) fdip->primitives->primitives[n];

            for (int j = 0; j < psgp->nsegments; j++) {
                tsegment[j].x1 = _XLUT16(psgp->segments[j]->x1) + x;
                tsegment[j].y1 = _YLUT16(psgp->segments[j]->y1) + y;
                tsegment[j].x2 = _XLUT16(psgp->segments[j]->x2) + x;
                tsegment[j].y2 = _YLUT16(psgp->segments[j]->y2) + y;
            }
            xcb_poly_segment(futer->screen->xcb_conn, xcb_drawable,
                             pen ? pen : *psgp->pen, psgp->nsegments,
                             tsegment);

            break;
        default:
            NOPE("unknown drawable %d",
                 fdip->primitives->primitives[n]->futype);
        };
    }
}

void futer_draw_one_on_xcb_drawable(void *p,
                                    xcb_drawable_t xcb_drawable,
                                    futer_position_t *pp) {
    xcb_point_t tline[1024];
    xcb_rectangle_t trect[1024];
    xcb_segment_t tsegment[1024];

    futer_drawable_t *fdp;

    futer_polyfill *pfp;
    futer_polyline *plp;
    futer_polyrect *prp;
    futer_polysegment *psgp;
    futer_copyarea *cap;
    int16_t x, y;

    _p_to_fdp;

    memset(&tline, 0, sizeof tline);
    memset(&trect, 0, sizeof trect);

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
        if (!fdp->_drawinfo->primitives->primitives[n]) {
            debugprintf(D_WTF "gap in primitive sequence\n");
            fdp->state->error |= FUTER_S_DRAWINFO_CORRUPTED;
            return;
        }

        if (!(futer_primitive *) fdp->_drawinfo->primitives
                 ->primitives[n]
                 ->pen) {
            debugprintf(D_WTF "primitive missing the pen\n");
            fdp->state->error |= FUTER_S_DRAWINFO_PEN_MISSING;
            return;
        }

        switch (fdp->_drawinfo->primitives->primitives[n]->futype) {
        case FUTYPE_COPYAREA:
            cap = (futer_copyarea *)
                      fdp->_drawinfo->primitives->primitives[n];

            if (cap->src) {
#ifdef FUTER_DEBUG_COPYAREA
                debugprintf(
                    D_PLZ
                    "copyarea: %dx%d from %d,%d @%d to %d,%d @%d\n",
                    cap->width, cap->height, cap->srcx, cap->srcy,
                    cap->src, x, y, xcb_drawable);
#endif
                xcb_copy_area(futer->screen->xcb_conn, cap->src,
                              xcb_drawable, futer->screen->copyarea_gc,
                              cap->srcx, cap->srcy, x, y, cap->width,
                              cap->height);
            } else {
                debugprintf(D_LOL "copyarea has no src\n");
                fdp->state->error |= FUTER_S_COPYAREA_SRC_MISSING;
                return;
            }
            break;
        case FUTYPE_POLYFILL:
            pfp = (futer_polyfill *)
                      fdp->_drawinfo->primitives->primitives[n];

            for (int j = 0; j < pfp->npoints; j++) {
                tline[j].x = pfp->points[j]->x + x;
                tline[j].y = pfp->points[j]->y + y;
            }
            xcb_fill_poly(futer->screen->xcb_conn, xcb_drawable,
                          *pfp->pen, XCB_POLY_SHAPE_COMPLEX,
                          XCB_COORD_MODE_ORIGIN, pfp->npoints, tline);

            break;
        case FUTYPE_POLYLINE:
            plp = (futer_polyline *)
                      fdp->_drawinfo->primitives->primitives[n];

            for (int j = 0; j < plp->npoints; j++) {
                tline[j].x = plp->points[j]->x + x;
                tline[j].y = plp->points[j]->y + y;
            }
            xcb_poly_line(futer->screen->xcb_conn,
                          XCB_COORD_MODE_ORIGIN, xcb_drawable,
                          *plp->pen, plp->npoints, tline);

            break;
        case FUTYPE_POLYRECT:
            prp = (futer_polyrect *)
                      fdp->_drawinfo->primitives->primitives[n];

            for (int j = 0; j < prp->nrects; j++) {
                trect[j].x      = prp->rects[j]->x + x;
                trect[j].y      = prp->rects[j]->y + y;
                trect[j].width  = prp->rects[j]->width;
                trect[j].height = prp->rects[j]->height;
            }
            xcb_poly_rectangle(futer->screen->xcb_conn, xcb_drawable,
                               *prp->pen, prp->nrects, trect);

            break;
        case FUTYPE_POLYSEGMENT:
            psgp = (futer_polysegment *)
                       fdp->_drawinfo->primitives->primitives[n];

            for (int j = 0; j < psgp->nsegments; j++) {
                tsegment[j].x1 = psgp->segments[j]->x1 + x;
                tsegment[j].y1 = psgp->segments[j]->y1 + y;
                tsegment[j].x2 = psgp->segments[j]->x2 + x;
                tsegment[j].y2 = psgp->segments[j]->y2 + y;
            }
            xcb_poly_segment(futer->screen->xcb_conn, xcb_drawable,
                             *psgp->pen, psgp->nsegments, tsegment);

            break;
        default:
            debugprintf(D_WTF "unknown drawinfo primitive\n");
            fdp->state->error |= FUTER_S_DRAWINFO_CORRUPTED;
            return;
        };
    }
}

void futer_draw_on_xcb_drawable(futer_drawable_t **fdpp, size_t n,
                                xcb_drawable_t xcb_drawable) {
    if (!fdpp || !n)
        return;

    if (!xcb_drawable)
        NOPE("zero xcb_drawable");

    for (int i = 0; i < n; i++) {
        FUCHECK_DRAWABLE(fdpp[i]);

        if (!fdpp[i]->_drawinfo) {
            char *str;

            str = FUPRINT(fdpp[i]);
            debugprintf(D_MISC
                        "skipping %s because of missing drawinfo\n",
                        str);
            fdpp[i]->state->error |= FUTER_S_DRAWINFO_MISSING;
            free(str);
            continue;
        }

        if (fdpp[i]->_drawinfo->flags & FUTER_DRAWINFO_NOT_ON_SURFACE) {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->xcb_drawable, fdpp[i]->position);
        } else {
            futer_draw_one_on_xcb_drawable(fdpp[i], xcb_drawable,
                                           fdpp[i]->position);
        }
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
}

/* clear the area occupied by *p on xcb_drawable. uses *p size and eff_xy. */
void futer_clear_xcb_drawable(void *p, xcb_drawable_t xcb_drawable) {
    xcb_rectangle_t rect;
    futer_drawable_t *fdp;
    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);

    rect.x      = fdp->position->eff_x;
    rect.y      = fdp->position->eff_y;
    rect.width  = fdp->size->width;
    rect.height = fdp->size->height;

    xcb_poly_fill_rectangle(futer->screen->xcb_conn, xcb_drawable,
                            futer_gimme_pen(FUTER_COLPURP_BG, fdp)[1],
                            1, &rect);
}

/* works only with windows. clears the area from eff_xy to width x height. */
void futer_clear(void *p, xcb_drawable_t xcb_drawable) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);

    xcb_clear_area(futer->screen->xcb_conn, 0, xcb_drawable,
                   fdp->position->eff_x, fdp->position->eff_y,
                   fdp->size->width, fdp->size->height);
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

    return pixmap_id;
}

void futer_destroy_pixmap(xcb_pixmap_t pixmap_id) {
    xcb_free_pixmap(futer->screen->xcb_conn, pixmap_id);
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

#if 0
    dprintf(D_PLZ "copyarea %d,%d -> %d,%d sz %dx%d\n", srcx, srcy,
            dstx, dsty, fszp->width, fszp->height);
#endif

    xcb_copy_area(futer->screen->xcb_conn, src, dst,
                  futer->screen->copyarea_gc, srcx, srcy, dstx, dsty,
                  fszp->width, fszp->height);
}

void futer_flush(void) {
    if (!futer->screen)
        NOPE("no futer->screen?");
#ifdef FUTER_DEBUG_FLUSH_IS_SYNC
    xcb_aux_sync(futer->screen->xcb_conn);
#else
    xcb_flush(futer->screen->xcb_conn); /* in futer_flush() */
#endif
    futer_check_xcb_error();
}

void futer_sync(void) {
    if (!futer->screen)
        NOPE("no futer->screen?");
    xcb_aux_sync(futer->screen->xcb_conn);
    futer_check_xcb_error();
}
