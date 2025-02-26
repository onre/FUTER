#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

#include "drawinfo.h"

void futer_button_recalc(futer_button *fbp) {
    futer_point **pp;
    futer_size *extents;

    futer_polyline *plp;
    futer_polyfill *pfp;

    static futer_offset *off;

    int16_t zerocorr;

    zerocorr = 4;

    if (fbp->state->error)
        NOPE("button in error state");

    if (!off)
        off = futer_offset_new(0, 0);

    if (futer_get_pressed() == (futer_drawable *) fbp) {
        fbp->pens[0] =
            fbp->window->screen->palette->pen(FUTER_LTCYAN, 3);
        fbp->pens[1] = fbp->window->screen->palette->pen(FUTER_CYAN, 1);

        fbp->pens[2] =
            fbp->window->screen->palette->pen(FUTER_BLACK, 4);
        off->xoff = 2;
        off->yoff = 2;
    } else {
        fbp->pens[1] =
            fbp->window->screen->palette->pen(FUTER_LTCYAN, 3);
        fbp->pens[0] = fbp->window->screen->palette->pen(FUTER_CYAN, 1);

        fbp->pens[2] =
            fbp->window->screen->palette->pen(FUTER_LTCYAN, 3);

        off->xoff = 0;
        off->yoff = 0;
    }


    fbp->_drawinfo->size     = fbp->size;
    fbp->_drawinfo->position = fbp->position;

    futer_primitives_clear(fbp->_drawinfo->primitives);

    plp      = futer_polyline_new(3);
    plp->pen = &fbp->pens[0];

    futer_polyline_add_point(plp, zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, zerocorr, zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             zerocorr);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    plp      = futer_polyline_new(3);
    plp->pen = &fbp->pens[1];

    futer_polyline_add_point(plp, zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             zerocorr);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    if (futer_get_pressed() == (futer_drawable *) fbp) {
        int16_t onecorr;

        pfp = futer_polyfill_new(4);
        futer_polyfill_add_point(pfp, zerocorr + onecorr,
                                 fbp->size->height - zerocorr
                                     - onecorr);
        futer_polyfill_add_point(
            pfp, fbp->size->width - zerocorr - onecorr,
            fbp->size->height - zerocorr - onecorr);
        futer_polyfill_add_point(pfp,
                                 fbp->size->width - zerocorr - onecorr,
                                 zerocorr + onecorr);
        futer_polyfill_add_point(pfp, zerocorr + onecorr,
                                 zerocorr + onecorr);
        pfp->pen = &fbp->pens[0];

        futer_drawinfo_add_primitive(fbp->_drawinfo,
                                     (futer_primitive *) pfp);
    }

    if (fbp->label) {
        futer_primitives *labelp;

        labelp  = NULL;

        extents = futer_render_text_get_extents(
            fbp->label->text, fbp->style->font, fbp->scale);

        dprintf(D_MISC "text extents %d %d \n", extents->width,
                extents->height);

        labelp = futer_render_text(
            fbp->label->text, fbp->style->font, &fbp->pens[2],
            fbp->scale,
            (fbp->size->width / 2) - (extents->width / 2) + off->xoff,
            (fbp->size->height / 2) + off->yoff);

        if (!labelp)
            NOPE("got NULL for text polyline");

        for (int i = 0; i < labelp->nprimitives; i++)
            futer_drawinfo_add_primitive(fbp->_drawinfo,
                                         labelp->primitives[i]);

        free(extents);
        futer_primitives_destroy(labelp);
    }

    fbp->_drawinfo->flags = FUTER_DRAWINFO_CLEAR;

    fbp->state->draw      = FUTER_S_NEED_REDRAW;
}

void futer_button_refresh(futer_drawable *p) {
    futer_button *fbp;

    FUCHECK(p, FUTYPE_BUTTON);

    fbp = (futer_button *) p;

    if (fbp->state->error)
        return;

    if (fbp->state->draw >= FUTER_S_NEED_RECALC)
        futer_button_recalc(fbp);
}

static void futer_button_default_action(futer_generic *p,
                                        futer_event *e) {
    futer_button *fbp;

    FUCHECK(p, FUTYPE_BUTTON);
    FUCHECK(e, FUTYPE_EVENT);

    fbp = (futer_button *) p;

    eprintf("-- \"%s\" was clicked but has no handler for the action\n",
            fbp->label->text->bytes);
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fbp;

    calloc_and_check(fbp, 1, sizeof(futer_button));

    ONE_OF_FUTYPE(fbp, FUTYPE_BUTTON);

    futer_drawable_init((futer_drawable *) fbp, futer_button_refresh);

    calloc_and_check(fbp->label, 1, sizeof(futer_label));
    memcpy(fbp->label, futer_get_default_label(), sizeof(futer_label));

    fbp->label->futid = futid_create();

    fbp->click        = futer_button_default_action;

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
