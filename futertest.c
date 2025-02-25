#include "flucky-luke.h"
#include "futer/futer.h"

futer_window *mywin;

int main(int argc, char **argv) {
    futer_button *cancer_button, *ok_button;
    futer_text *important_message;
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

    important_message = futer_text_create(
        "hopeinen kuu luo merelle siltaa, ei tulla koskaan voisi kai tallaista iltaa, odotan turhaan sua armain, kuu kulkee pilven taakse, taas on meri harmain.");
    futer_drawable_set_size((futer_drawable *) important_message,
                            futer_size_new(600, 300));
    futer_drawable_set_position(
        (futer_drawable *) important_message,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_CENTER,
                           FUTER_POS_V_TOP));

    futer_window_add_child(mywin, (futer_drawable *) important_message);

    futer_window_map(mywin);
    futer_window_set_title(mywin,
                           futer_string_new("the FUTER you deserve"));


    if (!mywin->error)
        futer_yield();
    else
        eprintf("error :( mywin: %d\n", mywin->error);
}
