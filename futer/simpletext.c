#include "futer.h"
#include "hershey.h"
#include "font.h"
#include "fucros.h"
#include "os.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"

void futer_drawable_simpletext_recalc(void *p) {
    futer_drawable_simpletext_t *simpletextp;

    _p_to_simpletextp;

    if (!simpletextp->string) return;

    simpletextp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

void futer_drawable_simpletext_draw(void *p) {
    futer_drawable_simpletext_t *simpletextp;

    _p_to_simpletextp;

    if (!simpletextp->string) return;

    futer_drawinfo_clear_primitives(simpletextp->_drawinfo);

    simpletextp->extents = futer_render_text_get_real_extents(
        simpletextp->string, simpletextp->font, simpletextp->scale
    );

    futer_drawinfo_add_primitives(
        simpletextp->_drawinfo,
        futer_render_text(
            simpletextp->string,
            simpletextp->font,
            simpletextp->pen,
            simpletextp->scale,
            0 - simpletextp->extents->left,
            0 - simpletextp->extents->up
        )
    );
}

futer_drawable_simpletext_t *futer_drawable_simpletext_create(
    char *str, int use_text_colours, futer_font_hershey_t *font
) {
    futer_drawable_simpletext_t *simpletextp;
    futer_string_t *stringp;

    calloc_and_check(simpletextp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(simpletextp, FUTYPE_SIMPLETEXT);

    simpletextp->traits = FUTER_TRAIT_DISPLAY_TEXT;

    futer_drawable_init(simpletextp);

    simpletextp->d.recalc   = futer_drawable_simpletext_recalc;
    simpletextp->d.redraw   = futer_drawable_simpletext_draw;

    simpletextp->set_string = futer_drawable_simpletext_set_string;
    simpletextp->scale      = FUTER_BASE_SCALE;

    if (str) stringp = futer_string_new(str);
    else stringp = futer_string_new("no string supplied");

    simpletextp->set_string(simpletextp, stringp);
    futer_string_destroy(stringp);

    if (use_text_colours) {
        simpletextp->pen =
            &futer_gimme_pen(FUTER_COLPURP_TEXTFG, simpletextp)[0];

        simpletextp->_drawinfo->bg =
            futer_gimme_rgb(FUTER_COLPURP_TEXTBG, simpletextp);
    } else {
        simpletextp->pen =
            &futer_gimme_pen(FUTER_COLPURP_FG, simpletextp)[0];

        simpletextp->_drawinfo->bg =
            futer_gimme_rgb(FUTER_COLPURP_BG, simpletextp);
    }

    if (font) simpletextp->font = font;
    else simpletextp->font = futer->style->font;

    return simpletextp;
}

void futer_drawable_simpletext_set_string(
    void *p, futer_string_t *fsp
) {
    futer_drawable_simpletext_t *simpletextp;

    _p_to_simpletextp;

    FUCHECK(fsp, FUTYPE_STRING);

    if (simpletextp->string) futer_string_destroy(simpletextp->string);

    simpletextp->string = futer_string_copy(fsp);

    simpletextp->state->draw |= FUTER_S_MUST_REDRAW;
}
