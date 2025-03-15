#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "xcb.h"
#include "gfxbuf.h"

futer_window_t *futer_window_xcb_create(futer_window_t *fwp) {
    uint32_t mask;
    uint32_t values[4];

    FUCHECK(fwp, FUTYPE_WINDOW);

    memset(&values, 0, sizeof values);

    mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;

    /*     values[0] = futer_gimme_rgb(FUTER_COLPURP_BG, NULL); */
    values[0] = futer->screen->xcb_screen->black_pixel;
    values[1] =
        XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_BUTTON_RELEASE
        | XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_STRUCTURE_NOTIFY
        | XCB_EVENT_MASK_RESIZE_REDIRECT | XCB_EVENT_MASK_POINTER_MOTION
        | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE;

    if (!(fwp->wstate & FUTER_W_INITIALIZED))
        NOPE("fwp not FUTER_W_INITIIALIZED");
#if 0
    fwp->xcb_window = futer_get_xcb_id(fwp, FUTER_XI_WINDOW);

    xcb_create_window(
        _xcb_c,                        /* connection */
        XCB_COPY_FROM_PARENT,          /* color depth, get from root */
        fwp->xcb_window,               /* window id */
        fwp->screen->xcb_screen->root, /* parent */
        fwp->position->x,              /* desired xpos */
        fwp->position->y,              /* desired ypos */
        fwp->size->width,              /* width */
        fwp->size->height,             /* height */
        0,                             /* border */
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        fwp->screen->xcb_screen->root_visual, mask, values);
#endif

    fwp->wstate |= FUTER_W_XCB_CREATED;

    futer_drawable_allocate_buffers(fwp);

    futer_flush(); /* in create_window() */

    return fwp;
}
