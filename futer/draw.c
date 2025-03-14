#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "gfxbuf.h"
#include "drawinfo.h"

/**
 * rest of this hard-to-categorize jank is in xcbdraw.c
 */

#if 0
void futer_draw(futer_drawable_t **fdpp, size_t n) {
    if (!fdpp || !n)
        return;

    for (int i = 0; i < n; i++) {
        FUCHECK_DRAWABLE(fdpp[i]);

        if (!fdpp[i]->_drawinfo) {
            char *str;

            str = FUPRINT(fdpp[i]);
            debugprintf(D_MISC
                        "skipping %s because of missing drawinfo\n",
                        str);
            free(str);
            continue;
        }

        if (fdpp[i]->_drawinfo->flags & FUTER_DRAWINFO_NOT_ON_SURFACE) {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->, fdpp[i]->position);
        } else {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->surface->,
                fdpp[i]->position);
        }
    }
}
#endif

/* draws n drawables. pointed to by fdpp, on gfxbufp */
void futer_draw_on_gfxbuf(
    futer_drawable_t **fdpp, size_t n, futer_gfxbuf_t *gfxbufp
) {
    if (!fdpp || !n || !gfxbufp) NOPE("won't");

    for (int i = 0; i < n; i++) {
        FUCHECK_DRAWABLE(fdpp[i]);

        if (!fdpp[i]->_drawinfo) {
            char *str;

            str = FUPRINT(fdpp[i]);
            debugprintf(
                D_MISC "skipping %s because of missing drawinfo\n", str
            );
            fdpp[i]->state->error |= FUTER_S_DRAWINFO_MISSING;
            free(str);
            continue;
        }

        gfxbufp->v->draw(gfxbufp, fdpp[i]->_drawinfo);
    }
}

/* LEGACY: draws n drawables. pointed to by fdpp, on xcb_drawable*/
void futer_draw_on_xcb_drawable(
    futer_drawable_t **fdpp, size_t n, xcb_drawable_t xcb_drawable
) {
    if (!fdpp || !n) return;

    if (!xcb_drawable) NOPE("zero xcb_drawable");

    for (int i = 0; i < n; i++) {
        FUCHECK_DRAWABLE(fdpp[i]);

        if (!fdpp[i]->_drawinfo) {
            char *str;

            str = FUPRINT(fdpp[i]);
            debugprintf(
                D_MISC "skipping %s because of missing drawinfo\n", str
            );
            fdpp[i]->state->error |= FUTER_S_DRAWINFO_MISSING;
            free(str);
            continue;
        }

        futer_draw_one_on_xcb_drawable(
            fdpp[i], xcb_drawable, fdpp[i]->position
        );
    }
}

/* draws one drawable on its back or front. position not used? */
void futer_draw_one(void *p, futer_position_t *positionp) {
    futer_drawable_t *drawablep;
    futer_gfxbuf_t *bufp;

    _p_to_drawablep;

    bufp = (drawablep->_drawinfo->flags & FUTER_DRAWINFO_USE_BACKBUF)
               ? drawablep->back
               : drawablep->front;

    if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_CLEAR)
        bufp->v->clear(bufp);

#ifdef FUTER_DEBUG_DRAWING
    char *strwhat;
    strwhat = FUPRINT(fdp);
    debugprintf(D_WTF "drawing: %s\n", strwhat);
    debugprintf(
        D_WTF "surface: %d, coordinates: %d, %d\n", xcb_drawable, x, y
    );

    free(strwhat);
#endif

    bufp->v->draw(bufp, drawablep->_drawinfo);
}

/* add a border with dimensions to a drawinfo */
void futer_draw_add_border(
    futer_drawinfo *dip, int32_t x, int32_t y, uint32_t width,
    uint32_t height, uint8_t border_width, futer_border_type_t type
) {
    int32_t corr_x, corr_y, corr_w, corr_h, corr;
    futer_rgb_t topleft, bottomright;
    futer_polyline *polylinep;
    futer_pixel_t pix;

    switch (type) {
    case FUTER_BORDER_TYPE_RAISED_EXP:
        pix.value = futer->color_scheme->entries[FUTER_COLPURP_BG]->rgb;
        pix.octet[1] += pix.octet[1] / 2;
        pix.octet[2] += pix.octet[2] / 2;
        pix.octet[3] += pix.octet[3] / 2;
        topleft   = pix.value;

        pix.value = futer->color_scheme->entries[FUTER_COLPURP_BG]->rgb;
        pix.octet[1] = (pix.octet[1] >> 1);
        pix.octet[2] = (pix.octet[2] >> 1);
        pix.octet[3] = (pix.octet[3] >> 1);
        bottomright  = pix.value;
        break;
    case FUTER_BORDER_TYPE_RAISED:
        topleft =
            futer->color_scheme->entries[FUTER_COLPURP_TOPLEFT]->rgb;
        bottomright =
            futer->color_scheme->entries[FUTER_COLPURP_BOTTOMRIGHT]
                ->rgb;
        break;
    case FUTER_BORDER_TYPE_SUNKEN:
        topleft =
            futer->color_scheme->entries[FUTER_COLPURP_BOTTOMRIGHT]
                ->rgb;
        bottomright =
            futer->color_scheme->entries[FUTER_COLPURP_TOPLEFT]->rgb;
        break;
    default:
        return;
    }

    corr                  = border_width / 2;

    corr_x                = x + corr;
    corr_y                = y + corr;
    corr_w                = width - corr - corr;
    corr_h                = height - corr - corr;

    polylinep             = futer_polyline_new(3);

    polylinep->rgb        = topleft;
    polylinep->line_width = border_width;

    /* lower left -> upper left -> upper right */
    futer_polyline_add_point(polylinep, corr_x, corr_y + corr_h);
    futer_polyline_add_point(polylinep, corr_x, corr_y);
    futer_polyline_add_point(polylinep, corr_x + corr_w, corr_y);

    futer_drawinfo_add_primitive(dip, polylinep);

    polylinep             = futer_polyline_new(3);

    polylinep->rgb        = bottomright;
    polylinep->line_width = border_width;

    futer_polyline_add_point(polylinep, corr_x + corr_w, corr_y);
    futer_polyline_add_point(
        polylinep, corr_x + corr_w, corr_y + corr_h
    );
    futer_polyline_add_point(polylinep, corr_x, corr_y + corr_h);

    futer_drawinfo_add_primitive(dip, polylinep);
}
