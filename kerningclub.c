#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#include "kerningclub.h"

static futer_window *mainwin;

void update(kerningclub_state_t *state) {

    futer_drawable_request_refresh(state->glyphgrid);
    futer_drawable_request_refresh(state->glyphcanvas);
}

void linewidthminus_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;
    if (state->lineweight > 0) {
        state->lineweight--;
        render_cb(p, fep);
    }
}

void linewidthplus_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;
    if (state->lineweight < FUTER_LINE_WEIGHTS - 1) {
        state->lineweight++;
        render_cb(p, fep);
    }
}

void render_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;
    futer_string *str;

    futer_grid_clear(state->glyphgrid);

    str = futer_string_new("ABCdef\nGHIjkl\nMNOpqrs\nTUVWxyz");
    futer_grid_draw_on_grid(
        state->glyphgrid,
        futer_render_text(str, futer->prog->style->font,
                          &futer_gimme_pen(FUTER_COLPURP_EMPHASIS,
                                           NULL)[state->lineweight],
                          FUTER_BASE_SCALE, 0, 0));
    futer_string_destroy(str);

    update(state);
}

void zoomin_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;

    state->glyphgrid->zoom += state->glyphgrid->zoom / 4;
    update(state);
}

void zoomout_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;

    state->glyphgrid->zoom -= state->glyphgrid->zoom / 4;

    update(state);
}


void quit_cb(void *p, futer_event *fep) { futer_quit(0); }

int main(int argc, char **argv) {
    futer_button *asdf;

    kerningclub_state_t *s;

    uint16_t buttonheight, buttonwidth, buttonoffset;

    futer_init("The Kerning Club afternoon session");

    mainwin = futer_window_create_proportional(2, 1, 8);
    futer_window_set_title(
        mainwin,
        futer_string_new("The Kerning Club afternoon session"));
    calloc_and_check(s, 1, sizeof(kerningclub_state_t));

    futer->prog->state = s;

    s->font            = futer->prog->style->font;

    /* 2016x992 */
    buttonheight       = _ftems(2, 1, futer->prog->style);
    buttonwidth        = futer_fraction(1, 8, mainwin->size->width);
    buttonoffset       = futer_fraction(3, 24, mainwin->size->width);

    s->quit            = futer_button_create(NULL);
    s->quit->set_size(s->quit,
                      futer_size_new(buttonwidth, buttonheight));
    s->quit->set_position(s->quit, futer_position_new(0, 0));

    s->quit->set_placement(
        s->quit,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM));

    /* , FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                         FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM)

			 , 0, 0,
			 FUTER_POS_H_RIGHT, FUTER_POS_V_ABS) */

    s->quit->click = quit_cb;

    futer_button_set_label(s->quit, futer_string_new("Quit"));
    futer_window_add_child(mainwin, s->quit);


    s->render = futer_button_create(NULL);
    s->render->set_size(s->render,
                        futer_size_new(buttonwidth, buttonheight));
    s->render->set_position(
        s->render,
        futer_position_new(buttonoffset, buttonheight * 2 + EMS(2, 6)));

    s->render->set_placement(
        s->render,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_BOTTOM));
    s->render->click = render_cb;

    futer_button_set_label(s->render, futer_string_new("Render"));
    futer_window_add_child(mainwin, s->render);

    s->zoomin = futer_button_create(NULL);
    s->zoomin->set_size(s->zoomin,
                        futer_size_new(buttonwidth, buttonheight));

    s->zoomin->set_position(
        s->zoomin, futer_position_new(buttonoffset, EMS(2, 0)));
    s->zoomin->set_placement(
        s->zoomin,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->zoomin->click = zoomin_cb;

    futer_button_set_label(s->zoomin, futer_string_new("Magnify -"));
    futer_window_add_child(mainwin, s->zoomin);

    s->zoomout = futer_button_create(NULL);
    s->zoomout->set_size(s->zoomout,
                         futer_size_new(buttonwidth, buttonheight));

    s->zoomout->set_position(
        s->zoomout,
        futer_position_new(buttonoffset, buttonheight + EMS(2, 4)));

    s->zoomout->set_placement(
        s->zoomout,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->zoomout->click = zoomout_cb;

    futer_button_set_label(s->zoomout, futer_string_new("Magnify +"));
    futer_window_add_child(mainwin, s->zoomout);

    s->linewidthplus = futer_button_create(NULL);
    s->linewidthplus->set_size(
        s->linewidthplus, futer_size_new(buttonwidth, buttonheight));

    s->linewidthplus->set_position(
        s->linewidthplus,
        futer_position_new(buttonoffset, buttonheight * 3 + EMS(2, 8)));

    s->linewidthplus->set_placement(
        s->linewidthplus,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->linewidthplus->click = linewidthplus_cb;

    futer_button_set_label(s->linewidthplus,
                           futer_string_new("Line width +"));
    futer_window_add_child(mainwin, s->linewidthplus);



    s->linewidthminus = futer_button_create(NULL);
    s->linewidthminus->set_size(
        s->linewidthminus, futer_size_new(buttonwidth, buttonheight));

    s->linewidthminus->set_position(
        s->linewidthminus,
        futer_position_new(buttonoffset,
                           buttonheight * 4 + EMS(2, 10)));

    s->linewidthminus->set_placement(
        s->linewidthminus,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->linewidthminus->click = linewidthminus_cb;

    futer_button_set_label(s->linewidthminus,
                           futer_string_new("Line width -"));
    futer_window_add_child(mainwin, s->linewidthminus);





    s->glyphcanvas = futer_canvas_create(
        futer_size_new(futer_fraction(1, 2, mainwin->size->width),
                       mainwin->size->height - EMS(6, 0)),
        futer_position_new(futer_fraction(1, 4, mainwin->size->width),
                           EMS(2, 0)));

    s->glyphcanvas->set_placement(
        s->glyphcanvas,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE, 0, 0,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));

    s->glyphcanvas->set_style(s->glyphcanvas, futer_style_new(NULL));
    s->glyphcanvas->style->color_scheme =
        futer_color_scheme_copy(futer_create_default_color_scheme());
    s->glyphcanvas->style->color_scheme->entries[FUTER_COLPURP_BG] =
        &futer->screen->palette->entries[FUTER_BLACK];


    /* 100, 100, 10, 10, 5, 8 */

    s->glyphgrid = futer_grid_create(
        500, 500, 50, 50, 10, 100,
        FUTER_GRIDOPT_HILIT_AXIS | FUTER_GRIDOPT_DRAW_SUBDIVISIONS);
    s->glyphgrid->set_size(s->glyphgrid, s->glyphcanvas->size);
    s->glyphgrid->set_position(s->glyphgrid, futer->zero_position);
    s->glyphgrid->set_placement(s->glyphgrid, futer->default_placement);

    s->glyphgrid->gridpen = &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->subdivpen =
        &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->highlightpen =
        &futer->screen->palette->entries[242].gc[1];

    futer_canvas_add_child(s->glyphcanvas, s->glyphgrid);

    futer_window_add_child(mainwin, s->glyphcanvas);

    s->zoomlevel = futer_text_create("Zoom 234");
    s->zoomlevel->set_size(s->zoomlevel,
                           futer_size_new(EMS(12, 0), EMS(2, 0)));
    s->zoomlevel->set_position(
        s->zoomlevel, futer_position_new(0, buttonheight + EMS(2, 0)));
    s->zoomlevel->set_placement(
        s->zoomlevel,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_BOTTOM,
                            FUTER_POS_H_LEFT, FUTER_POS_V_ABS));
    futer_window_add_child(mainwin, s->zoomlevel);

    futer_window_map(mainwin);

    futer_is_now();

    return 0;
}
