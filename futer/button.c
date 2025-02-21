#include "futer.h"
#include "../os.h"
#include "../x11.h"

futer_drawinfo *futer_button_get_drawinfo(futer_drawable *p) {
    futer_button *fbp;
    futer_drawinfo *ret;

    if (p->futype != FUTYPE_BUTTON)
        NOPE("wrong type offered: %d", p->futype);

    fbp                          = (futer_button *) p;

    ret                          = calloc(1, sizeof(futer_drawinfo));

    ret->size                    = futer_size_new(200, 64);

    ret->polylines               = calloc(3, sizeof(futer_polyline *));

    ret->polylines[0]            = futer_polyline_new(3);

    ret->polylines[0]->points[0] = futer_point_new(0, 0);
    ret->polylines[0]->points[1] = futer_point_new(200, 0);
    ret->polylines[0]->points[2] = futer_point_new(200, 64);
    ret->polylines[0]->pen = futer_get_default_style()->colormap->ooh;

    ret->polylines[1]      = futer_polyline_new(3);

    ret->polylines[1]->points[0] = futer_point_new(200, 64);
    ret->polylines[1]->points[1] = futer_point_new(0, 64);
    ret->polylines[1]->points[2] = futer_point_new(0, 0);
    ret->polylines[1]->pen = futer_get_default_style()->colormap->wow;

    ret->polylines[2]      = NULL;

    return ret;
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fwp;

    fwp = calloc(1, sizeof(futer_button));
    if (!fwp)
        NOPE("calloc");

    OF_FUTYPE(fwp, FUTYPE_BUTTON);

    fwp->state = futer_state_new();

    fwp->label = calloc(1, sizeof(futer_label));
    if (!fwp->label)
        NOPE("calloc");
    memcpy(fwp->label, futer_get_default_label(), sizeof(futer_label));
    fwp->label->futid = futid_create();

    fwp->get_drawinfo = futer_button_get_drawinfo;

    if (confp == NULL) {
    }

    return fwp;
}

futer_button *futer_button_set_label(futer_button *fwp,
                                     futer_string *title) {
    fwp->label->text = title;

    return fwp;
}
