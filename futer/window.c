#include "futer.h"
#include "../os.h"
#include "../x11.h"

/**
 * 1. create 
 * 2. setup
 * 3. cheat a bit - only create the xcb window when absolutely have to
 * 4. use internal states to prevent wrong order
 */


futer_window *futer_window_create(futer_window_config *fwcp) {
    futer_window *fwp;

    fwp = calloc(1, sizeof(futer_window));
    if (!fwp)
        NOPE("calloc");

    OF_FUTYPE(fwp, FUTYPE_WINDOW);

    fwp->children =
        calloc(FUTER_INITIAL_CHILDREN, sizeof(futer_generic *));
    if (!fwp->children)
        NOPE("calloc");
    fwp->achildren = FUTER_INITIAL_CHILDREN;

    if (fwcp != NULL)
        fwp->config = fwcp;
    else {
        fwp->config = calloc(1, sizeof(futer_window_config));
        if (!fwp->config)
            NOPE("calloc");
    }

    if (fwp->config->style == NULL)
        fwp->config->style = futer_get_default_style();

    fwp->screen = futer_get_screen();

    fwp->wstate = FUTER_W_INITIALIZED;

    return fwp;
}

futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title) {
    if (fwp->config->title)
        free(fwp->config->title);

    fwp->config->title = title;

    xcb_change_property(fwp->screen->xcb_conn, XCB_PROP_MODE_REPLACE,
                        fwp->win, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8,
                        fwp->config->title->len,
                        fwp->config->title->bytes);


    return fwp;
}

futer_window *futer_window_add_child(futer_window *fwp,
                                     futer_generic *child) {
    if (fwp->nchildren == fwp->achildren) {
        errno         = 0;
        fwp->children = reallocarray(fwp->children, fwp->achildren * 2,
                                     sizeof(futer_generic *));
        if (errno)
            NOPE("reallocarray");
    }

    fwp->children[fwp->nchildren] = child;

    fwp->nchildren++;
    return fwp;
}

futer_window *futer_window_map(futer_window *fwp) {
    C();

    if (!(fwp->config->size.width))
        fwp->error |= FUTER_W_NEED_WIDTH;
    if (!(fwp->config->size.height))
        fwp->error |= FUTER_W_NEED_HEIGHT;
    if (!(fwp->config->style))
        fwp->error |= FUTER_W_NEED_STYLE;

    if (fwp->error)
        return fwp;

    if (!(fwp->wstate & FUTER_W_XCB_CREATED))
        futer_window_xcb_create(fwp);

    xcb_map_window(fwp->screen->xcb_conn, fwp->win);

    xcb_flush(fwp->screen->xcb_conn);

    return fwp;
}

futer_window *futer_window_xcb_create(futer_window *fwp) {
    uint32_t mask;
    uint32_t values[4];
    uint32_t thicknesses[3];

    thicknesses[0] = FUTER_LINE_THIN;
    thicknesses[1] = FUTER_LINE_MEDIUM;
    thicknesses[2] = FUTER_LINE_THICK;

    C();

    memset(&values, 0, sizeof values);

    mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;

    values[0] = fwp->screen->xcb_screen->black_pixel;
    values[1] = XCB_EVENT_MASK_EXPOSURE
                | XCB_EVENT_MASK_STRUCTURE_NOTIFY
                | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE;

    if (!(fwp->wstate & FUTER_W_INITIALIZED))
        NOPE("fwp not FUTER_W_INITIIALIZED");

    fwp->win = xcb_generate_id(fwp->screen->xcb_conn);

    xcb_create_window(
        fwp->screen->xcb_conn,         /* connection */
        XCB_COPY_FROM_PARENT,          /* color depth, get from root */
        fwp->win,                      /* window id */
        fwp->screen->xcb_screen->root, /* parent */
        fwp->config->position.x,       /* desired xpos */
        fwp->config->position.y,       /* desired ypos */
        fwp->config->size.width,       /* width */
        fwp->config->size.height,      /* height */
        0,                             /* border */
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        fwp->screen->xcb_screen->root_visual, mask, values);

    fwp->wstate |= FUTER_W_XCB_CREATED;

    futer_check_xcb_error();

    fwp->bg  = calloc(3, sizeof(xcb_gcontext_t));
    fwp->fg  = calloc(3, sizeof(xcb_gcontext_t));
    fwp->ooh = calloc(3, sizeof(xcb_gcontext_t));
    fwp->wow = calloc(3, sizeof(xcb_gcontext_t));
    fwp->yay = calloc(3, sizeof(xcb_gcontext_t));
    fwp->nay = calloc(3, sizeof(xcb_gcontext_t));

    mask     = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH | XCB_GC_CAP_STYLE
           | XCB_GC_JOIN_STYLE;

    values[2] = XCB_CAP_STYLE_ROUND;
    values[3] = XCB_JOIN_STYLE_ROUND;

    for (int i = 0; i < 3; i++) {
        fwp->bg[i]  = xcb_generate_id(fwp->screen->xcb_conn);
        fwp->fg[i]  = xcb_generate_id(fwp->screen->xcb_conn);
        fwp->ooh[i] = xcb_generate_id(fwp->screen->xcb_conn);
        fwp->wow[i] = xcb_generate_id(fwp->screen->xcb_conn);
        fwp->yay[i] = xcb_generate_id(fwp->screen->xcb_conn);
        fwp->nay[i] = xcb_generate_id(fwp->screen->xcb_conn);

        values[1]   = thicknesses[i];

        values[0]   = fwp->config->style->colormap->bg;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->bg[i], fwp->win, mask,
                      values);

        values[0] = fwp->config->style->colormap->fg;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->fg[i], fwp->win, mask,
                      values);

        values[0] = fwp->config->style->colormap->ooh;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->ooh[i], fwp->win,
                      mask, values);

        values[0] = fwp->config->style->colormap->wow;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->wow[i], fwp->win,
                      mask, values);

        values[0] = fwp->config->style->colormap->yay;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->yay[i], fwp->win,
                      mask, values);

        values[0] = fwp->config->style->colormap->nay;
        xcb_create_gc(fwp->screen->xcb_conn, fwp->nay[i], fwp->win,
                      mask, values);
    }

    xcb_flush(fwp->screen->xcb_conn);
    futer_check_xcb_error();

    return fwp;
}
