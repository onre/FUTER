#include "futer.h"
#include "futypes.h"
#include "fucros.h"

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

        futer_draw_one_on_xcb_drawable(fdpp[i], xcb_drawable,
                                       fdpp[i]->position);
    }
}
