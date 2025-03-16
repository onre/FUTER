#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "font.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"
#include "lut.h"
#include "gfxbuf.h"

static xcb_point_t *_xcb_points;
static xcb_rectangle_t *_xcb_rectangles;
static xcb_segment_t *_xcb_segments;

static int _xcb_point_count, _xcb_rectangle_count, _xcb_segment_count;

static int _max_xcb_points;
static int _max_xcb_rectangles;
static int _max_xcb_segments;

static int futer_gfxbuf_check_state(futer_gfxbuf_t *gfxbufp) {
    switch (gfxbufp->state) {
    case FUTER_GFXBUF_S_READY:
        return 0;
    case FUTER_GFXBUF_S_UNINITIALIZED:
        debugprintf(D_GFX "gfxbuf not initialized yet\n");
        return 1;
    case FUTER_GFXBUF_S_NULL_DRAWINFO:
        debugprintf(D_GFX "drawinfo == NULL\n");
        return 1;
    case FUTER_GFXBUF_S_DRAWINFO_ERROR:
        debugprintf(D_GFX "drawinfo has an active error state\n");
        return 1;
    default:
        debugprintf(D_GFX "unknown error state\n");
        return 1;
    }
}

static void futer_gfxbuf_xcb_allocate(void) {
    _xcb_point_count     = FUTER_XCB_POINTS;
    _xcb_rectangle_count = FUTER_XCB_RECTANGLES;
    _xcb_segment_count   = FUTER_XCB_SEGMENTS;

    calloc_and_check(
        _xcb_points, _xcb_point_count, sizeof(xcb_point_t)
    );
    calloc_and_check(
        _xcb_rectangles, _xcb_rectangle_count, sizeof(xcb_rectangle_t)
    );
    calloc_and_check(
        _xcb_segments, _xcb_segment_count, sizeof(xcb_segment_t)
    );
}


static futer_errorstate_t futer_gfxbuf_xcb_draw_primitive(
    futer_gfxbuf_t *gfxbufp, futer_primitive *primitivep, int32_t x,
    int32_t y
) {

    futer_polysegment_t *polysegmentp;
    futer_polyfill_t *polyfillp;
    futer_polyline_t *polylinep;
    futer_polyrect_t *polyrectp;
    futer_copyarea_t *copyareap;
    futer_pen_t *pen;

    if (!primitivep) {
        debugprintf(D_WTF "gap in primitive sequence\n");
        return FUTER_S_DRAWINFO_CORRUPTED;
    }

    if (!primitivep->pen && !primitivep->rgb) {
        debugprintf(D_WTF "primitive missing the pen and rgb info\n");
        return FUTER_S_DRAWINFO_PEN_MISSING;
    }

    if (!_xcb_segments || !_xcb_rectangles || !_xcb_points)
        futer_gfxbuf_xcb_allocate();

    if (primitivep->pen) {
        pen = primitivep->pen;
    } else {
        pen = &gfxbufp->xcb->draw_gc;
        gfxbufp->v->set_draw_colour(gfxbufp, primitivep->rgb);
        gfxbufp->v->set_line_width(gfxbufp, primitivep->line_width);
    }

    _check_draw_op(gfxbufp->owner, 0);

    switch (primitivep->futype) {
    case FUTYPE_COPYAREA:
        copyareap = (futer_copyarea_t *) primitivep;
#ifdef FUTER_DEBUG_COPYAREA
        {
            char *srcstr, *dststr;
            dststr = FUPRINT(gfxbufp);
            srcstr = FUPRINT(copyareap->src);

            debugprintf(
                D_PLZ
                "copyarea: \n\t\t\t\t     %4dx%4d\n\t\t\t\tfrom %4d,%4d @ %s\n\t\t\t\t  to %4d,%4d @ %s\n",
                copyareap->width,
                copyareap->height,
                copyareap->srcx,
                copyareap->srcy,
                srcstr,
                copyareap->dstx,
                copyareap->dsty,
                dststr
            );
            free(srcstr);
            free(dststr);
        }
#endif
        if (copyareap->src)
            xcb_copy_area(
                _xcb_c,
                copyareap->src->xcb->drawable,
                gfxbufp->xcb->drawable,
                *gfxbufp->xcb->copy_gc,
                copyareap->srcx,
                copyareap->srcy,
                copyareap->dstx,
                copyareap->dsty,
                copyareap->width,
                copyareap->height
            );
        else {
            debugprintf(D_LOL "copyarea has no src\n");
            return FUTER_S_COPYAREA_SRC_MISSING;
        }
        INCDRAWSTAT(copyareas);
        break;
    case FUTYPE_POLYFILL:
        polyfillp = (futer_polyfill_t *) primitivep;

        for (int j = 0; j < polyfillp->npoints; j++) {
            if (j == _xcb_point_count)
                NOPE("increase FUTER_XCB_POINTS");

            _xcb_points[j].x = polyfillp->points[j]->x + x;
            _xcb_points[j].y = polyfillp->points[j]->y + y;

            if (j > _max_xcb_points) _max_xcb_points = j;
            INCDRAWSTAT(polyfillpoints);
        }
        xcb_fill_poly(
            _xcb_c,
            gfxbufp->xcb->drawable,
            *pen,
            XCB_POLY_SHAPE_COMPLEX,
            XCB_COORD_MODE_ORIGIN,
            polyfillp->npoints,
            _xcb_points
        );
        INCDRAWSTAT(polyfills);
        break;
    case FUTYPE_POLYLINE:
        polylinep = (futer_polyline_t *) primitivep;

        for (int j = 0; j < polylinep->npoints; j++) {
            if (j == _xcb_point_count)
                NOPE("increase FUTER_XCB_POINTS");
            _xcb_points[j].x = polylinep->points[j]->x + x;
            _xcb_points[j].y = polylinep->points[j]->y + y;

            if (j > _max_xcb_points) _max_xcb_points = j;
            INCDRAWSTAT(polylinepoints);
        }
        xcb_poly_line(
            _xcb_c,
            XCB_COORD_MODE_ORIGIN,
            gfxbufp->xcb->drawable,
            *pen,
            polylinep->npoints,
            _xcb_points
        );
        INCDRAWSTAT(polylines);
        break;
    case FUTYPE_POLYRECT:
        polyrectp = (futer_polyrect_t *) primitivep;

        for (int j = 0; j < polyrectp->nrects; j++) {
            if (j == _xcb_rectangle_count)
                NOPE("increase FUTER_XCB_RECTANGLES");
            _xcb_rectangles[j].x      = polyrectp->rects[j]->x + x;
            _xcb_rectangles[j].y      = polyrectp->rects[j]->y + y;
            _xcb_rectangles[j].width  = polyrectp->rects[j]->width;
            _xcb_rectangles[j].height = polyrectp->rects[j]->height;

            if (j > _max_xcb_rectangles) _max_xcb_rectangles = j;
            INCDRAWSTAT(rectangles);
        }
        xcb_poly_rectangle(
            _xcb_c,
            gfxbufp->xcb->drawable,
            *pen,
            polyrectp->nrects,
            _xcb_rectangles
        );
        INCDRAWSTAT(polyrectangles);
        break;
    case FUTYPE_POLYSEGMENT:
        polysegmentp = (futer_polysegment_t *) primitivep;

        for (int j = 0; j < polysegmentp->nsegments; j++) {
            if (j == _xcb_segment_count) {
                reallocarray_and_check(
                    _xcb_segments,
                    (_xcb_segment_count *= 2),
                    sizeof(xcb_segment_t)
                );
                debugprintf(
                    D_MEM "reallocated _xcb_segments to %d\n",
                    _xcb_segment_count
                );
            }

            _xcb_segments[j].x1 = polysegmentp->segments[j]->x1 + x;
            _xcb_segments[j].y1 = polysegmentp->segments[j]->y1 + y;
            _xcb_segments[j].x2 = polysegmentp->segments[j]->x2 + x;
            _xcb_segments[j].y2 = polysegmentp->segments[j]->y2 + y;

            if (j > _max_xcb_segments) _max_xcb_segments = j;
            INCDRAWSTAT(segments);
        }
        xcb_poly_segment(
            _xcb_c,
            gfxbufp->xcb->drawable,
            *pen,
            polysegmentp->nsegments,
            _xcb_segments
        );
        INCDRAWSTAT(polysegments);
        break;
    default:
        debugprintf(D_WTF "unknown drawinfo primitive\n");
        return FUTER_S_UNKNOWN_PRIMITIVE;
    };

    _check_draw_op(gfxbufp->owner, 0);

    return FUTER_S_NO_NEWS;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_copy_area(
    futer_gfxbuf_t *gfxbufp, futer_gfxbuf_t *srcbuf, int32_t srcx,
    int32_t srcy, int32_t dstx, int32_t dsty, uint32_t width,
    uint32_t height
) {
    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

#ifdef FUTER_DEBUG_COPYAREA
    {
        char *srcstr, *dststr;
        dststr = FUPRINT(gfxbufp);
        srcstr = FUPRINT(srcbuf);

        debugprintf(
            D_PLZ
            "copyarea: \n\t\t\t\t     %4dx%4d\n\t\t\t\tfrom %4d,%4d @ %s\n\t\t\t\t  to %4d,%4d @ %s\n",
            width,
            height,
            srcx,
            srcy,
            srcstr,
            dstx,
            dsty,
            dststr
        );
        free(srcstr);
        free(dststr);
    }
#endif
    xcb_copy_area(
        _xcb_c,
        srcbuf->xcb->drawable,
        gfxbufp->xcb->drawable,
        *gfxbufp->xcb->copy_gc,
        srcx,
        srcy,
        dstx,
        dsty,
        width,
        height
    );
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_clear_area(
    futer_gfxbuf_t *gfxbufp, int32_t x, int32_t y, uint32_t width,
    uint32_t height
) {
    xcb_rectangle_t rect;
    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

#ifdef FUTER_DEBUG_CLEAR
    {
        char *dstr;
        dstr = FUPRINT(gfxbufp);
        debugprintf(
            D_X "clearing %s: %d, %d %dx%d\n", dstr, x, y, width, height
        );
        free(dstr);
    }
#endif

    if (gfxbufp->xcb->type == FUTER_GFXBUF_XCB_WINDOW) {
        xcb_clear_area(
            _xcb_c, 0, gfxbufp->xcb->drawable, x, y, width, height
        );
    } else {
        rect.x      = x;
        rect.y      = y;
        rect.width  = width;
        rect.height = height;

        xcb_poly_fill_rectangle(
            _xcb_c,
            gfxbufp->xcb->drawable,
            gfxbufp->xcb->clear_gc,
            1,
            &rect
        );
    }
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_clear(futer_gfxbuf_t *gfxbufp) {
    xcb_rectangle_t rect;
    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

#ifdef FUTER_DEBUG_CLEAR
    {
        char *dstr;
        dstr = FUPRINT(gfxbufp);
        debugprintf(
            D_X "clearing %s: %d, %d %dx%d\n",
            dstr,
            0,
            0,
            gfxbufp->width,
            gfxbufp->height
        );
        free(dstr);
    }
#endif

    if (gfxbufp->xcb->type == FUTER_GFXBUF_XCB_WINDOW) {
        xcb_clear_area(
            _xcb_c,
            0,
            gfxbufp->xcb->drawable,
            0,
            0,
            gfxbufp->width,
            gfxbufp->height
        );
    } else {
        rect.x      = 0;
        rect.y      = 0;
        rect.width  = gfxbufp->width;
        rect.height = gfxbufp->height;

        xcb_poly_fill_rectangle(
            _xcb_c,
            gfxbufp->xcb->drawable,
            gfxbufp->xcb->clear_gc,
            1,
            &rect
        );
    }
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
};

static futer_gfxbuf_t *futer_gfxbuf_xcb_set_draw_colour(
    futer_gfxbuf_t *gfxbufp, futer_rgb_t rgb
) {
    uint32_t values[1];
    uint32_t mask;

    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

    mask      = XCB_GC_FOREGROUND;
    values[0] = rgb;

    xcb_change_gc(_xcb_c, gfxbufp->xcb->draw_gc, mask, values);
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_set_bg_colour(
    futer_gfxbuf_t *gfxbufp, futer_rgb_t rgb
) {
    uint32_t values[1];
    uint32_t mask;

    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

    mask      = XCB_GC_FOREGROUND;
    values[0] = rgb;

    xcb_change_gc(_xcb_c, gfxbufp->xcb->clear_gc, mask, values);
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_set_line_width(
    futer_gfxbuf_t *gfxbufp, uint8_t width
) {
    uint32_t values[1];
    uint32_t mask;

    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

    mask      = XCB_GC_LINE_WIDTH;
    values[0] = width;

    xcb_change_gc(_xcb_c, gfxbufp->xcb->draw_gc, mask, values);
    _check_draw_op(gfxbufp->owner, 0);
    return gfxbufp;
}

static futer_gfxbuf_t *futer_gfxbuf_xcb_draw(
    futer_gfxbuf_t *gfxbufp, futer_drawinfo_t *dip,
    futer_transmogrifier_chain_t *chainp
) {
    if (futer_gfxbuf_check_state(gfxbufp)) return gfxbufp;

    if (!dip) {
        gfxbufp->state = FUTER_GFXBUF_S_NULL_DRAWINFO;
        return gfxbufp;
    }

    FUCHECK(dip, FUTYPE_DRAWINFO);

    if (dip->error) {
        gfxbufp->state = FUTER_GFXBUF_S_DRAWINFO_ERROR;
        return gfxbufp;
    }

    if (!dip->position) dip->position = futer->zero_position;

    if (chainp) chainp->f->run(chainp);

#if 0
    if (dip->flags & FUTER_DRAWINFO_CLEAR) {
        gfxbufp->v->set_bg_colour(gfxbufp, dip->bg);
        gfxbufp->v->clear(gfxbufp);
    }
#endif

    for (int i = 0; i < dip->primitives->nprimitives; i++)
        dip->error |= futer_gfxbuf_xcb_draw_primitive(
            gfxbufp,
            dip->primitives->primitives[i],
            dip->position->x,
            dip->position->y
        );

    return gfxbufp;
}
static void futer_gfxbuf_xcb_destroy(futer_gfxbuf_t *gfxbufp) {
    if (gfxbufp->xcb->drawable) {
        if (gfxbufp->xcb->type == FUTER_GFXBUF_XCB_WINDOW) {
            xcb_unmap_window(_xcb_c, gfxbufp->xcb->drawable);
            xcb_destroy_window(_xcb_c, gfxbufp->xcb->drawable);
        } else xcb_free_pixmap(_xcb_c, gfxbufp->xcb->drawable);
    }

    free(gfxbufp->xcb);
}

futer_gfxbuf_xcb_t *futer_gfxbuf_xcb_new(futer_gfxbuf_t *gfxbufp) {
    futer_xcb_id_usage_enum purpose;
    futer_gfxbuf_xcb_t *xcbp;
    uint32_t mask, values[2];

    calloc_and_check(xcbp, 1, sizeof(futer_gfxbuf_xcb_t));

    if (gfxbufp->owner->futype == FUTYPE_WINDOW
        && gfxbufp->purpose == FUTER_GFXBUF_PURPOSE_WINDOW)
        xcbp->type = FUTER_GFXBUF_XCB_WINDOW;
    else xcbp->type = FUTER_GFXBUF_XCB_PIXMAP;

    xcbp->copy_gc = &futer->screen->copyarea_gc;

    if (gfxbufp->purpose == FUTER_GFXBUF_PURPOSE_FRONT)
        purpose = FUTER_XI_FRONTBUF;
    else if (gfxbufp->purpose == FUTER_GFXBUF_PURPOSE_BACK)
        purpose = FUTER_XI_BACKBUF;
    else if (gfxbufp->purpose == FUTER_GFXBUF_PURPOSE_WINDOW)
        purpose = FUTER_XI_WINDOW;
    else purpose = FUTER_XI_PIXMAP;

    xcbp->drawable = futer_get_xcb_id(gfxbufp->owner, purpose);

    xcbp->draw_gc  = futer_get_xcb_id(gfxbufp->owner, FUTER_XI_PEN_GC);

    if (xcbp->type == FUTER_GFXBUF_XCB_WINDOW) {
        mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
        values[0] = futer_gimme_rgb(
            (gfxbufp->owner->traits & FUTER_TRAIT_DISPLAY_TEXT)
                ? FUTER_COLPURP_TEXTBG
                : FUTER_COLPURP_BG,
            gfxbufp->owner
        );
        values[1] = FUTER_XCB_WINDOW_DEFAULT_EVENT_MASK;

        xcb_create_window(
            _xcb_c,
            _bpp_t_to_depth(gfxbufp->depth),
            xcbp->drawable,
            futer->screen->xcb_screen->root, /* parent */
            gfxbufp->owner->position->x,     /* desired xpos */
            gfxbufp->owner->position->y,     /* desired ypos */
            gfxbufp->width,                  /* width */
            gfxbufp->height,                 /* height */
            0,                               /* border */
            XCB_WINDOW_CLASS_INPUT_OUTPUT,
            futer->screen->xcb_screen->root_visual,
            mask,
            values
        );

        xcb_map_window(_xcb_c, xcbp->drawable);

        futer_flush(); /* in futer_window_map() */
    } else {
        xcb_create_pixmap(
            _xcb_c,
            _bpp_t_to_depth(gfxbufp->depth),
            xcbp->drawable,
            futer->screen->xcb_screen->root,
            gfxbufp->width,
            gfxbufp->height
        );
    }

    mask      = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;
    values[0] = futer_gimme_rgb(
        (gfxbufp->owner->traits & FUTER_TRAIT_DISPLAY_TEXT)
            ? FUTER_COLPURP_TEXTFG
            : FUTER_COLPURP_FG,
        gfxbufp->owner
    );
    values[1] = 1;

    xcb_create_gc(_xcb_c, xcbp->draw_gc, xcbp->drawable, mask, values);

    xcbp->clear_gc =
        futer_get_xcb_id(gfxbufp->owner, FUTER_XI_CLEAR_GC);

    mask      = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;
    values[0] = futer_gimme_rgb(
        (gfxbufp->owner->traits & FUTER_TRAIT_DISPLAY_TEXT)
            ? FUTER_COLPURP_TEXTBG
            : FUTER_COLPURP_BG,
        gfxbufp->owner
    );
    values[1] = 1;

    xcb_create_gc(_xcb_c, xcbp->clear_gc, xcbp->drawable, mask, values);

    calloc_and_check(xcbp->v, 1, sizeof(futer_gfxbuf_vtable_t));

    xcbp->v->clear           = futer_gfxbuf_xcb_clear;
    xcbp->v->copy_area       = futer_gfxbuf_xcb_copy_area;
    xcbp->v->clear_area      = futer_gfxbuf_xcb_clear_area;
    xcbp->v->set_draw_colour = futer_gfxbuf_xcb_set_draw_colour;
    xcbp->v->set_bg_colour   = futer_gfxbuf_xcb_set_bg_colour;
    xcbp->v->set_line_width  = futer_gfxbuf_xcb_set_line_width;
    xcbp->v->draw            = futer_gfxbuf_xcb_draw;
    xcbp->v->destroy         = futer_gfxbuf_xcb_destroy;

    _check_draw_op(gfxbufp->owner, 0);

    return xcbp;
}
