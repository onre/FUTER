#include "futer.h"
#include "hershey.h"
#include "font.h"
#include "fucros.h"

#include "drawinfo.h"

static void futer_button_draw_state(void *p, int pressed) {
    futer_button *fbp;

    futer_pen_t *smalltextpen, *textpen, *topleftpen, *bottomrightpen,
        *bgpen;

    futer_extents *extents;

    futer_polyline *plp;
    futer_polyfill *pfp;

    static futer_offset *off;
    static futer_position_t *pos;

    int16_t zerocorr, onecorr;

    _p_to_fbp;

    zerocorr = 4;
    onecorr  = 2;

    if (fbp->state->error)
        NOPE("button in error state");

    if (!off)
        off = futer_offset_new(0, 0);
    if (!pos)
        pos = futer_position_new(0, 0);

    textpen      = &futer_gimme_pen(FUTER_COLPURP_FG, fbp)[1];
    smalltextpen = &futer_gimme_pen(FUTER_COLPURP_FG, fbp)[0];

    futer_primitives_clear(fbp->_drawinfo->primitives);

    if (pressed) {
        bgpen = &futer_gimme_pen(FUTER_COLPURP_BG, fbp)[1];

        topleftpen =
            &futer_gimme_pen(FUTER_COLPURP_BOTTOMRIGHT, fbp)[1];
        bottomrightpen =
            &futer_gimme_pen(FUTER_COLPURP_TOPLEFT, fbp)[1];

        off->xoff = 2;
        off->yoff = 2;

        pos->y    = fbp->size->height;
    } else {
        topleftpen = &futer_gimme_pen(FUTER_COLPURP_TOPLEFT, fbp)[1];
        bottomrightpen =
            &futer_gimme_pen(FUTER_COLPURP_BOTTOMRIGHT, fbp)[1];

        off->xoff = 0;
        off->yoff = 0;

        pos->y    = 0;
    }

    plp      = futer_polyline_new(3);
    plp->pen = topleftpen;

    futer_polyline_add_point(plp, zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, zerocorr, zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             zerocorr);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    plp      = futer_polyline_new(3);
    plp->pen = bottomrightpen;

    futer_polyline_add_point(plp, zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             fbp->size->height - zerocorr);
    futer_polyline_add_point(plp, fbp->size->width - zerocorr,
                             zerocorr);

    futer_drawinfo_add_primitive(fbp->_drawinfo,
                                 (futer_primitive *) plp);

    if (futer->pressed == (futer_drawable_t *) fbp) {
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
        pfp->pen = bgpen;

        futer_drawinfo_add_primitive(fbp->_drawinfo,
                                     (futer_primitive *) pfp);
    }

    if (fbp->label) {
        futer_primitives *labelp;
        xcb_gcontext_t *pen;
        char *extstr;

        labelp  = NULL;

        extents = futer_render_text_get_real_extents(
            fbp->label->text, fbp->style->font, fbp->scale);

        while ((extents->down - extents->up)
               > fbp->size->height - _ftems(0, 4, fbp->style)) {
            fbp->scale = fbp->scale - 8;
            debugprintf(D_HMM "scale... %d\n", fbp->scale);

            free(extents);

            extents = futer_render_text_get_real_extents(
                fbp->label->text, fbp->style->font, fbp->scale);
        }

#ifdef FUTER_DEBUG_EXTENTS
        extstr = FUPRINT(extents);
        debugprintf(D_WTF "... %s\n", extstr);
        free(extstr);
#endif

        if (fbp->scale < 0x40)
            pen = textpen;
        else
            pen = smalltextpen;

        labelp = futer_render_text(
            fbp->label->text, fbp->style->font, pen, fbp->scale,
            (fbp->size->width / 2) - (extents->right / 2) + off->xoff,
            (fbp->size->height / 2) + off->yoff);

        if (!labelp)
            NOPE("got NULL for text polyline");

        for (int i = 0; i < labelp->nprimitives; i++)
            futer_drawinfo_add_primitive(fbp->_drawinfo,
                                         labelp->primitives[i]);

        free(extents);
        futer_primitives_destroy(labelp);
    }

    futer_draw_one_on_xcb_drawable(fbp, fbp->scratchpad, pos);
}

void futer_button_recalc(void *p) {
    futer_button *fbp;

    _p_to_fbp;

    if (!fbp->frontbuf || !fbp->backbuf)
        futer_drawable_allocate_buffers(fbp);

    if (fbp->scratchpad)
        futer_drawable_destroy_scratchpad(fbp->scratchpad);
    fbp->scratchpad = futer_drawable_create_scratchpad(
        fbp, fbp->size->height * 2, fbp->size->width);

    futer_button_draw_state(p, 0);
    futer_button_draw_state(p, 1);

    fbp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

void futer_button_draw(void *p) {
    futer_copyarea *cap;
    futer_button *fbp;

    _p_to_fbp;

    futer_drawinfo_clear_primitives(fbp->_drawinfo);

    if ((futer_drawable_t *) fbp == futer->pressed) {
        cap = futer_copyarea_new(0, fbp->size->height, fbp->size->width,
                                 fbp->size->height, fbp->scratchpad);
    } else {
        cap = futer_copyarea_new(0, 0, fbp->size->width,
                                 fbp->size->height, fbp->scratchpad);
    }

    futer_drawinfo_add_primitive(fbp->_drawinfo, cap);

    fbp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

static void futer_button_default_action(void *p, futer_event *e) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(e, FUTYPE_EVENT);

    eprintf("-- \"%s\" was clicked but has no handler for the action\n",
            fbp->label->text->bytes);
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fbp;

    calloc_and_check(fbp, 1, sizeof(futer_button));

    ONE_OF_FUTYPE(fbp, FUTYPE_BUTTON);

    fbp->traits = FUTER_TRAIT_WANT_HITBOX | FUTER_TRAIT_WANT_BACKBUF;

    futer_drawable_init(fbp, futer_drawable_refresh,
                        futer_button_recalc, futer_button_draw);

    fbp->process_event = futer_drawable_process_event;
    fbp->eventmask = FUTER_E_REDRAW_REQUEST | FUTER_E_REFRESH_REQUEST
                     | FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE;


    calloc_and_check(fbp->label, 1, sizeof(futer_label));
    memcpy(fbp->label, futer_get_default_label(), sizeof(futer_label));

    fbp->label->futid = futid_create();

    fbp->click        = futer_button_default_action;

    return fbp;
}

void futer_button_set_position(void *p, futer_position_t *fpp) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(fpp, FUTYPE_POSITION);

    if (!fpp)
        NOPE("futer_position == NULL");
    fbp->position = fpp;
}

void futer_button_set_label(void *p, futer_string *title) {
    futer_button *fbp;

    _p_to_fbp;

    if (!title)
        NOPE("futer_string == NULL");
    fbp->label->text = title;
}

void futer_button_set_size(void *p, futer_size_t *fsp) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(fsp, FUTYPE_SIZE);

    if (!fsp)
        NOPE("futer_size == NULL");
    fbp->size = fsp;
}
