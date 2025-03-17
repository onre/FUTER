#include "futer.h"
#include "hershey.h"
#include "font.h"
#include "fucros.h"
#include "gfxbuf.h"

#include "drawinfo.h"

static void futer_button_draw_state(void *p, int pressed) {
    futer_button *fbp;

    futer_pen_t *smalltextpen, *textpen;

    futer_extents *extents;

    static futer_offset_t *off;

    _p_to_fbp;

    if (fbp->state->error) NOPE("button in error state");

    if (!off) off = futer_offset_new(0, 0);

    textpen      = &futer_gimme_pen(FUTER_COLPURP_FG, fbp)[1];
    smalltextpen = &futer_gimme_pen(FUTER_COLPURP_FG, fbp)[0];

    futer_primitives_clear(fbp->_drawinfo->primitives);

    if (pressed) {
        off->xoff                   = 2;
        off->yoff                   = 2;

        fbp->_drawinfo->position->y = fbp->size->height;
    } else {
        off->xoff                   = 0;
        off->yoff                   = 0;

        fbp->_drawinfo->position->y = 0;
    }

    futer_draw_add_border(
        fbp->_drawinfo,
        0,
        0,
        fbp->size->width,
        fbp->size->height,
        fbp->style->border_width,
        pressed ? FUTER_BORDER_TYPE_SUNKEN : FUTER_BORDER_TYPE_RAISED
    );

    if (fbp->label) {
        futer_primitives_t *labelp;
        futer_transmogrifier_chain_t *chainp;
        futer_transmogrifier_args_t *argsp;

        labelp  = NULL;

        extents = futer_render_text_get_real_extents(
            fbp->label->text, fbp->style->font, fbp->scale
        );

        while ((extents->down - extents->up)
               > fbp->size->height - _ftems(0, 4, fbp->style)) {
            fbp->scale = fbp->scale - 8;
            debugprintf(D_HMM "scale... %d\n", fbp->scale);

            free(extents);

            extents = futer_render_text_get_real_extents(
                fbp->label->text, fbp->style->font, fbp->scale
            );
        }

#ifdef FUTER_DEBUG_EXTENTS
        {
            char *extstr;
            extstr = FUPRINT(extents);
            debugprintf(D_WTF "... %s\n", extstr);
            free(extstr);
        }
#endif

        argsp = futer_transmogrifier_args_new(
            FUTER_TRANSMOGRIFIER_OFFSET,
            (futer_transmogrifier_arg_t) (int32_t) ((fbp->size->width
                                                         / 2
                                                     - extents->right
                                                           / 2)
                                                    + off->xoff),
            (futer_transmogrifier_arg_t) (int32_t) (fbp->size->height
                                                        / 2
                                                    + off->yoff)
        );

        chainp = futer_transmogrifier_chain_new(argsp);

        labelp = futer_render_text_better(
            fbp->label->text,
            fbp->style->font,
            futer_gimme_rgb(FUTER_COLPURP_FG, fbp),
            1,
            chainp
        );

        if (!labelp) NOPE("got NULL for text");

        futer_drawinfo_add_primitives(fbp->_drawinfo, labelp);

        free(extents);
    }

    if (pressed) fbp->pressed = futer_drawinfo_copy(fbp->_drawinfo);
    else fbp->normal = futer_drawinfo_copy(fbp->_drawinfo);

    fbp->scratchpad->v->draw(fbp->scratchpad, fbp->_drawinfo, NULL);
}

futer_drawinfo_t *futer_button_get_drawinfo(void *p) {
    futer_button *fbp;

    _p_to_fbp;

    if (!fbp->pressed || !fbp->normal) fbp->d.recalc(fbp);

    if ((futer_drawable_t *) fbp == futer->pressed) return fbp->pressed;
    else return fbp->normal;
}

void futer_button_recalc(void *p) {
    futer_button *fbp;

    _p_to_fbp;

    if (fbp->scratchpad) fbp->scratchpad->v->destroy(fbp->scratchpad);

    fbp->scratchpad = futer_drawable_create_scratchpad(
        fbp, fbp->size->width, fbp->size->height * 2, _root_bpp_t
    );

    futer_button_draw_state(fbp, 0);
    futer_button_draw_state(fbp, 1);

    fbp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

void futer_button_draw(void *p) {
    futer_copyarea_t *cap;
    futer_button *fbp;

    _p_to_fbp;

    futer_drawinfo_clear_primitives(fbp->_drawinfo);

    cap = futer_copyarea_new(
        0, 0, 0, 0, fbp->size->width, fbp->size->height, fbp->scratchpad
    );
    if ((futer_drawable_t *) fbp == futer->pressed)
        cap->srcy += fbp->size->height;

    futer_drawinfo_add_primitive(fbp->_drawinfo, cap);
}

static void futer_button_default_action(void *p, futer_event_t *e) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(e, FUTYPE_EVENT);

    eprintf(
        "-- \"%s\" was clicked but has no handler for the action\n",
        fbp->label->text->bytes
    );
}

futer_button *futer_button_create(futer_widget_config *confp) {
    futer_button *fbp;

    calloc_and_check(fbp, 1, sizeof(futer_button));

    ONE_OF_FUTYPE(fbp, FUTYPE_BUTTON);

    fbp->traits = FUTER_TRAIT_WANT_HITBOX;

    futer_drawable_init(fbp);

    fbp->d.recalc        = futer_button_recalc;
    fbp->d.redraw        = futer_button_draw;
    fbp->d.process_event = futer_drawable_process_event;

    fbp->eventmask = FUTER_E_BUTTON_PRESS | FUTER_E_BUTTON_RELEASE;

    calloc_and_check(fbp->label, 1, sizeof(futer_label));
    memcpy(fbp->label, futer_get_default_label(), sizeof(futer_label));

    fbp->label->futid   = futid_create();

    fbp->d.click        = futer_button_default_action;
    fbp->d.get_drawinfo = futer_button_get_drawinfo;

    return fbp;
}

void futer_button_set_position(void *p, futer_position_t *fpp) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(fpp, FUTYPE_POSITION);

    if (!fpp) NOPE("futer_position == NULL");
    fbp->position = fpp;
}

void futer_button_set_label(void *p, futer_string_t *title) {
    futer_button *fbp;

    _p_to_fbp;

    if (!title) NOPE("futer_string == NULL");
    fbp->label->text = title;
}

void futer_button_set_size(void *p, futer_size_t *fsp) {
    futer_button *fbp;

    _p_to_fbp;

    FUCHECK(fsp, FUTYPE_SIZE);

    if (!fsp) NOPE("futer_size == NULL");
    fbp->size = fsp;
}
