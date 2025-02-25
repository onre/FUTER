#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

#include "drawinfo.h"

void futer_button_recalc(futer_button *fbp) {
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
        fbp->pens[0] =
            fbp->window->screen->palette->pen(FUTER_MAGENTA, 1);
        fbp->pens[1] = fbp->window->screen->palette->pen(FUTER_CYAN, 1);
        break;
    default:
        fbp->pens[1] =
            fbp->window->screen->palette->pen(FUTER_MAGENTA, 1);
        fbp->pens[0] = fbp->window->screen->palette->pen(FUTER_CYAN, 1);
        break;
    };

    fbp->pens[2] = fbp->window->screen->palette->pen(FUTER_LTCYAN, 3);

    fbp->_drawinfo->size     = fbp->size;
    fbp->_drawinfo->position = fbp->position;

    plp                      = futer_polyline_new(3);
    plp->pen                 = &fbp->pens[0];

    futer_polyline_add_point(plp, 0, fbp->size->height);
    futer_polyline_add_point(plp, 0, 0);
    futer_polyline_add_point(plp, fbp->size->width, 0);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    plp      = futer_polyline_new(3);
    plp->pen = &fbp->pens[1];

    futer_polyline_add_point(plp, 0, fbp->size->height);
    futer_polyline_add_point(plp, fbp->size->width, fbp->size->height);
    futer_polyline_add_point(plp, fbp->size->width, 0);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    if (fbp->label) {
        futer_primitives *labelp;

        labelp  = NULL;

        extents = futer_render_text_hershey_get_extents(
            fbp->label->text, 100);

        dprintf(D_MISC "text extents %d %d \n", extents->width,
                extents->height);

        labelp = futer_render_text_hershey(
            fbp->label->text, &fbp->pens[2], 100,
            (fbp->size->width / 2) - (extents->width / 2),
            (fbp->size->height / 2));

        if (!labelp)
            NOPE("got NULL for text polyline");

        for (int i = 0; i < labelp->nprimitives; i++)
            futer_drawinfo_add_primitive(fbp->_drawinfo,
                                         labelp->primitives[i]);

        free(labelp);
    }

    fbp->_drawinfo->flags = FUTER_DRAWINFO_CLEAR;

    fbp->state->draw      = FUTER_S_ALL_GOOD;
}

void futer_button_refresh(futer_drawable *p) {
    futer_button *fbp;

    FUCHECK(p, FUTYPE_BUTTON);

    fbp = (futer_button *) p;

    if (fbp->state->error)
        return;

    if (fbp->state->draw >= FUTER_S_NEED_RECONF)
        futer_button_recalc(fbp);
}

static void klik(futer_generic *p, futer_event *e) {
    futer_button *fbp;

    FUCHECK(p, FUTYPE_BUTTON);
    FUCHECK(e, FUTYPE_EVENT);

    fbp = (futer_button *) p;

    if (e->type == FUTER_E_BUTTON_PRESS) {
        dprintf(D_WOW "button \"%s\" was pressed\n",
                fbp->label->text->bytes);
    } else {
        dprintf(D_WOW "button \"%s\" was released\n",
                fbp->label->text->bytes);
    }
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fbp;

    calloc_and_check(fbp, 1, sizeof(futer_button));

    ONE_OF_FUTYPE(fbp, FUTYPE_BUTTON);

    futer_drawable_init((futer_drawable *) fbp, futer_button_refresh);

    calloc_and_check(fbp->label, 1, sizeof(futer_label));
    memcpy(fbp->label, futer_get_default_label(), sizeof(futer_label));

    fbp->label->futid   = futid_create();

    fbp->button_press   = klik;
    fbp->button_release = klik;

    return fbp;
}

void futer_button_set_position(futer_button *fbp, futer_position *fpp) {
    FUCHECK(fpp, FUTYPE_POSITION);

    if (!fpp)
        NOPE("futer_position == NULL");
    fbp->position = fpp;
}

void futer_button_set_label(futer_button *fbp, futer_string *title) {
    if (!title)
        NOPE("futer_string == NULL");
    fbp->label->text = title;
}

void futer_button_set_size(futer_button *fbp, futer_size *fsp) {
    FUCHECK(fsp, FUTYPE_SIZE);

    if (!fsp)
        NOPE("futer_size == NULL");
    fbp->size = fsp;
}
