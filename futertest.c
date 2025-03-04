#include "flucky-luke.h"
#include "futer/futer.h"
#include "futer/lut.h"

futer_window *mywin;
static futer_text *important_message;
#if 0
void biggertext(futer_generic *p, futer_event *e) {
    futer_button *fbp;

    important_message->scale += 5;
    important_message->state->draw = FUTER_S_NEED_RECALC;
    futer_draw_all_windows();
}

void smallertext(futer_generic *p, futer_event *e) {
    futer_button *fbp;

    important_message->scale -= 5;
    important_message->state->draw = FUTER_S_NEED_RECALC;
    futer_draw_all_windows();
}

void quit(futer_generic *p, futer_event *e) { futer_quit(0); }

int main(int argc, char **argv) {
    futer_text *another_message;
    futer_button *cancer_button, *ok_button, *third_button;
    futer_window_config *conf;

    conf = calloc(1, sizeof(futer_window_config));
    if (!conf)
        NOPE("calloc");

    conf->position.x  = 0;
    conf->position.y  = 0;

    conf->size.width  = 800;
    conf->size.height = 600;

    futer_init();
    mywin = futer_window_create(conf);
#if 1
    ok_button = futer_button_create(NULL);
    futer_button_set_label(ok_button, futer_string_new("OK"));
    futer_button_set_size(ok_button, futer_size_new(200, 64));
    futer_button_set_position(
        ok_button, futer_position_new(
                       0, 0, FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                       FUTER_POS_H_LEFT, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mywin, (futer_drawable *) ok_button);

    cancer_button = futer_button_create(NULL);
    futer_button_set_label(cancer_button, futer_string_new("Cancer"));
    futer_button_set_size(cancer_button, futer_size_new(200, 64));
    futer_button_set_position(
        cancer_button,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_RIGHT,
                           FUTER_POS_V_BOTTOM));

    futer_window_add_child(mywin, (futer_drawable *) cancer_button);
#endif

    third_button = futer_button_create(NULL);
    futer_button_set_label(third_button, futer_string_new("?!\"#%"));
    futer_button_set_size(third_button, futer_size_new(200, 64));
    futer_button_set_position(
        third_button, futer_position_new(
                          0, 0, FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                          FUTER_POS_H_CENTER, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mywin, (futer_drawable *) third_button);
    ok_button->click     = biggertext;
    cancer_button->click = quit;

    important_message    = futer_text_create(
        "hopeinen kuu luo merelle siltaa, ei tulla koskaan voisi kai tallaista iltaa, odotan turhaan sua armain, kuu kulkee pilven taakse, taas on meri harmain.");
    important_message->scale = 0x20;

    futer_drawable_set_size((futer_drawable *) important_message,
                            futer_size_new(600, 300));
    futer_drawable_set_position(
        (futer_drawable *) important_message,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_CENTER,
                           FUTER_POS_V_TOP));

    futer_window_add_child(mywin, (futer_drawable *) important_message);

    another_message = futer_text_create("dis\n  is\n   de\n     futer");

    futer_drawable_set_size((futer_drawable *) another_message,
                            futer_size_new(400, 64));
    futer_drawable_set_position(
        (futer_drawable *) another_message,
        futer_position_new(0, 420, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_CENTER,
                           FUTER_POS_V_ABS));

    futer_window_add_child(mywin, (futer_drawable *) another_message);

    futer_window_map(mywin);
    futer_window_set_title(
        mywin, futer_string_new("the FUTER test application!"));

    if (!mywin->state->error)
        futer_is_now();
    else
        eprintf("error :( mywin: %d\n", mywin->state->error);
}
#endif
