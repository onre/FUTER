#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#include "kerningclub.h"

static futer_window *mainwin;

void render_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;
    futer_string *str;
    dprintf(D_PLZ "render engine go brrrrrm\n");
    str = futer_string_new("ugh");
    futer_grid_draw_on_grid(
        state->glyphgrid,
        futer_render_text(
            str, futer->prog->style->font,
            &futer_gimme_pen(FUTER_COLPURP_EMPHASIS, NULL)[1], 0x80, 0,
            0));
    futer_string_destroy(str);

    dprintf(D_WTF "zoom %d\n", state->glyphgrid->zoom);

    futer_drawable_request_refresh(state->glyphgrid);
}

void zoomin_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;

    state->glyphgrid->zoom++;

    dprintf(D_WTF "zoom %d\n", state->glyphgrid->zoom);
    futer_drawable_request_refresh(state->glyphgrid);
    futer_drawable_request_refresh(state->glyphcanvas);
}

void zoomout_cb(void *p, futer_event *fep) {
    kerningclub_state_t *state =
        (kerningclub_state_t *) futer->prog->state;

    state->glyphgrid->zoom--;

    dprintf(D_WTF "zoom %d\n", state->glyphgrid->zoom);
    futer_drawable_request_refresh(state->glyphgrid);
    futer_drawable_request_refresh(state->glyphcanvas);
}


void quit_cb(void *p, futer_event *fep) { futer_quit(0); }

int main(int argc, char **argv) {
    futer_button *asdf;

    kerningclub_state_t *state;

    futer_init("The Kerning Club");

    mainwin = futer_window_create_proportional(2, 1, 8);

    calloc_and_check(state, 1, sizeof(kerningclub_state_t));

    futer->prog->state = state;

    state->quit        = futer_button_create(NULL);
    state->quit->set_size(
        state->quit,
        futer_size_new(128, _ftems(2, 1, state->quit->style)));
    state->quit->set_position(state->quit, futer_position_new(0, 0));

    state->quit->set_placement(
        state->quit,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM));

    /* , FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                         FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM)

			 , 0, 0,
			 FUTER_POS_H_RIGHT, FUTER_POS_V_ABS) */

    state->quit->click = quit_cb;

    futer_button_set_label(state->quit, futer_string_new("Quit"));
    futer_window_add_child(mainwin, state->quit);


    state->render = futer_button_create(NULL);
    state->render->set_size(
        state->render,
        futer_size_new(128, _ftems(2, 1, state->render->style)));
    state->render->set_position(state->render,
                                futer_position_new(200, 0));

    state->render->set_placement(
        state->render,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_RIGHT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_BOTTOM));
    state->render->click = render_cb;

    futer_button_set_label(state->render, futer_string_new("Render"));
    futer_window_add_child(mainwin, state->render);

    state->zoomin = futer_button_create(NULL);
    state->zoomin->set_size(
        state->zoomin,
        futer_size_new(128, _ftems(2, 1, state->zoomin->style)));

    state->zoomin->set_position(state->zoomin,
                                futer_position_new(200, 0));

    state->zoomin->set_placement(
        state->zoomin,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    state->zoomin->click = zoomin_cb;

    futer_button_set_label(state->zoomin, futer_string_new("Zoom +"));
    futer_window_add_child(mainwin, state->zoomin);

    state->zoomout = futer_button_create(NULL);
    state->zoomout->set_size(
        state->zoomout,
        futer_size_new(128, _ftems(2, 1, state->zoomout->style)));

    state->zoomout->set_position(state->zoomout,
                                 futer_position_new(0, 200));

    state->zoomout->set_placement(
        state->zoomout,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    state->zoomout->click = zoomout_cb;

    futer_button_set_label(state->zoomout, futer_string_new("Zoom -"));
    futer_window_add_child(mainwin, state->zoomout);




    state->glyphcanvas = futer_canvas_create(
        futer_size_new(futer_fraction(3, 4, mainwin->size->width),
                       mainwin->size->height
                           - D_EM16THS(mainwin, 6, 0)),
        futer_position_new(0, D_EM16THS(mainwin, 2, 0)));

    state->glyphcanvas->set_placement(
        state->glyphcanvas,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL, 0, 0,
                            FUTER_POS_H_RIGHT, FUTER_POS_V_ABS));

    state->glyphcanvas->set_style(state->glyphcanvas,
                                  futer_style_new(NULL));
    state->glyphcanvas->style->color_scheme =
        futer_color_scheme_copy(futer_create_default_color_scheme());
    state->glyphcanvas->style->color_scheme->entries[FUTER_COLPURP_BG] =
        &futer->screen->palette->entries[FUTER_BLACK];


    /*    state->glyphgrid = futer_grid_create(
        1000, 200, 100, 20, 5, 10,
        FUTER_GRIDOPT_HILIT_AXIS | FUTER_GRIDOPT_DRAW_SUBDIVISIONS);
    */

    state->glyphgrid = futer_grid_create(
        100, 100, 10, 10, 5, 8,
        FUTER_GRIDOPT_HILIT_AXIS | FUTER_GRIDOPT_DRAW_SUBDIVISIONS);
    state->glyphgrid->set_size(state->glyphgrid,
                               state->glyphcanvas->size);
    state->glyphgrid->set_position(state->glyphgrid,
                                   futer->zero_position);
    state->glyphgrid->set_placement(state->glyphgrid,
                                    futer->default_placement);

    state->glyphgrid->gridpen =
        &futer->screen->palette->entries[238].gc[1];
    state->glyphgrid->subdivpen =
        &futer->screen->palette->entries[238].gc[1];
    state->glyphgrid->highlightpen =
        &futer->screen->palette->entries[242].gc[1];

    futer_canvas_add_child(state->glyphcanvas, state->glyphgrid);

    futer_window_add_child(mainwin, state->glyphcanvas);

    futer_window_map(mainwin);

    futer_is_now();

    return 0;
}
