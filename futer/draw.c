#include "futer.h"
#include "futypes.h"
#include "fucros.h"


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
                fdpp[i], fdpp[i]->xcb_drawable, fdpp[i]->position);
        } else {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->surface->xcb_drawable,
                fdpp[i]->position);
        }
    }
}
