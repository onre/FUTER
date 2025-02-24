#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

void futer_button_recalc(futer_button *fbp, futer_window *fwp) {
    futer_point **pp;
    futer_size *extents;

    futer_polyline *plp, **plpp;
    futer_generic **fgpp;

    xcb_gcontext_t stippletest;
    static futer_offset *off;

    if (fbp->state->error)
        return;

    if (!off)
        off = futer_offset_new(0, 8);

    switch (fbp->state->pointer) {
    case FUTER_S_PRESSED:
        fbp->pens[0] = fwp->screen->palette->pen(FUTER_MAGENTA, 1);
        fbp->pens[1] = fwp->screen->palette->pen(FUTER_CYAN, 1);
        break;
    default:
        fbp->pens[1] = fwp->screen->palette->pen(FUTER_MAGENTA, 1);
        fbp->pens[0] = fwp->screen->palette->pen(FUTER_CYAN, 1);
        break;
    };

    fbp->pens[2]         = fwp->screen->palette->pen(FUTER_LTCYAN, 3);

    fbp->_drawinfo->size = fbp->size;
    fbp->_drawinfo->position = fbp->position;

    futer_drawinfo_reallocate_primitives(fbp->_drawinfo, 8);

    plpp    = (futer_polyline **) futer_next_primitive(fbp->_drawinfo);

    (*plpp) = futer_polyline_new(3);
    (*plpp)->pen = &fbp->pens[0];

    futer_polyline_add_point(*plpp, 0, fbp->size->height);
    futer_polyline_add_point(*plpp, 0, 0);
    futer_polyline_add_point(*plpp, fbp->size->width, 0);

    plpp    = (futer_polyline **) futer_next_primitive(fbp->_drawinfo);

    (*plpp) = futer_polyline_new(3);
    (*plpp)->pen = &fbp->pens[1];

    futer_polyline_add_point(*plpp, 0, fbp->size->height);
    futer_polyline_add_point(*plpp, fbp->size->width,
                             fbp->size->height);
    futer_polyline_add_point(*plpp, fbp->size->width, 0);

    if (fbp->label) {
        futer_polyline **labelplp;

        extents = futer_render_text_hershey_get_extents(
            fbp->label->text, 100);

        dprintf(D_MISC "text extents %d %d \n", extents->width,
                extents->height);

        labelplp = futer_render_text_hershey(
            fbp->label->text, &fbp->pens[2], 100,
            (fbp->size->width / 2) - (extents->width / 2),
            (fbp->size->height / 2));

        if (!labelplp)
            NOPE("got NULL for text polyline");

        while (*labelplp) {
            plpp = (futer_polyline **) futer_next_primitive(
                fbp->_drawinfo);
            *plpp = *labelplp;
            labelplp++;
        }

        /* futer_move_polylines(fbp->_drawinfo->polylines, off); */
    }

    fbp->state->draw = FUTER_S_ALL_GOOD;
}

futer_drawinfo *futer_button_get_drawinfo(futer_drawable *p,
                                          futer_window *win) {
    futer_button *fbp;

    FUCHECK(p, FUTYPE_BUTTON);

    fbp = (futer_button *) p;

    if (fbp->state->error)
        return NULL;

    if (fbp->state->draw >= FUTER_S_NEED_RECONF)
        futer_button_recalc(fbp, win);

    return fbp->_drawinfo;
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fbp;

    calloc_and_check(fbp, 1, sizeof(futer_button));

    ONE_OF_FUTYPE(fbp, FUTYPE_BUTTON);

    futer_drawable_init((futer_drawable *) fbp,
                        futer_button_get_drawinfo);

    calloc_and_check(fbp->label, 1, sizeof(futer_label));
    memcpy(fbp->label, futer_get_default_label(), sizeof(futer_label));

    fbp->label->futid = futid_create();

    return fbp;
}

futer_button *futer_button_set_position(futer_button *fbp,
                                        futer_position *fpp) {
    if (!fpp)
        NOPE("futer_position == NULL");
    fbp->position = fpp;

    return fbp;
}

futer_button *futer_button_set_label(futer_button *fbp,
                                     futer_string *title) {
    if (!title)
        NOPE("futer_string == NULL");
    fbp->label->text = title;

    return fbp;
}

futer_button *futer_button_set_size(futer_button *fbp,
                                    futer_size *fsp) {
    if (!fsp)
        NOPE("futer_size == NULL");
    fbp->size = fsp;

    return fbp;
}
