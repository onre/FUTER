#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#define PROWS  12
#define PCOLS  18
#define PXSTEP 20
#define PYSTEP 20

static futer_window *mainwin;
static futer_colorpicker *colorpicker;

void quit(void *p, futer_event *e) { futer_quit(0); }

int main(int argc, char **argv) {
    futer_size_t *sizep;
    futer_position_t *positionp;
    futer_placement_t *placementp;
    futer_button *quit_button, *ok_button;
    char **buf;

    calloc_and_check(buf, 1, sizeof(char *));

    futer_init("the neverending test cycle");

    mainwin = futer_window_create(
        /* futer_size_new(X_SQUARES * 144 + 32, Y_SQUARES * 160 + 128), */
        futer_size_new(400, 400), futer_position_new(0, 0));
#if 0
    quit_button = futer_button_create(NULL);

    futer_button_set_label(quit_button, futer_string_new("Quit"));
    quit_button->set_size((futer_drawable_t *) quit_button,
                          futer_size_new(128, 48));
    quit_button->set_position((futer_drawable_t *) quit_button,
                              futer_position_new(0, 0));
    quit_button->set_placement(
        quit_button,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable_t *) quit_button);

    quit_button->click = quit;

    ok_button          = futer_button_create(NULL);

    futer_button_set_label(ok_button, futer_string_new("OK"));
    ok_button->set_size((futer_drawable_t *) ok_button,
                        futer_size_new(128, 48));
    ok_button->set_position((futer_drawable_t *) ok_button,
                            futer_position_new(0, 0));
    ok_button->set_placement(
        ok_button,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_LEFT, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable_t *) ok_button);

    /* ok_button->click = ok; */

#endif
    sizep     = futer_size_new(PCOLS * PXSTEP, (PROWS + 3) * PYSTEP);
    positionp = futer_position_new(0, 0);
    placementp =
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL, 0, 0,
                            FUTER_POS_H_CENTER, FUTER_POS_V_TOP);

    colorpicker = futer_colorpicker_create(0);
    colorpicker->set_size(colorpicker, sizep);
    colorpicker->set_position(colorpicker, positionp);
    colorpicker->set_placement(colorpicker, placementp);
    futer_window_add_child(mainwin, colorpicker);

    futer_window_set_title(mainwin, futer_string_new("Color picker"));

    futer_window_map(mainwin);

    if (!mainwin->state->error)
        futer_is_now();
    else
        eprintf("error :( mainwin: %d\n", mainwin->state->error);
}
