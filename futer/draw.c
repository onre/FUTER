#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "gfxbuf.h"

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
