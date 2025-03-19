#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

static futer_window_t *mainwin;

int main(int argc, char **argv) {
    futer_text *textp;
    futer_size_t *sizep;
    futer_string_t *stringp;
    futer_position_t *positionp;
    futer_placement_t *placementp;
    futer_transmogrifier_args_t *argsp;

    futer_init("textdemo");

    mainwin = futer_window_create(
        futer_size_new(800, 1200), futer_position_new(0, 0)
    );


    sizep      = futer_size_new(800, 1200);
    positionp  = futer_position_new(0, 0);
    placementp = futer_placement_new(
        FUTER_PLACEMENT_GRAVITATIONAL,
        0,
        0,
        FUTER_POS_H_CENTER,
        FUTER_POS_V_TOP
    );

    stringp = futer_string_new(FUTER_IPSUM);
    futer_string_analyze(stringp);
    textp = futer_text_create(NULL);
    textp->set_string(textp, stringp);
    textp->d.set_size(textp, sizep);
    textp->d.set_position(textp, positionp);
    textp->d.set_placement(textp, placementp);

    argsp = futer_transmogrifier_args_new(
        FUTER_TRANSMOGRIFIER_SCALE,
        (futer_transmogrifier_arg_t) (int32_t) 0x40,
        (futer_transmogrifier_arg_t) (int32_t) 0x40
    );

    textp->d.xmog_add(textp, argsp);

    mainwin->s.add_sub(mainwin, textp);

    futer_window_set_title(mainwin, futer_string_new("Text demo"));

    futer_window_map(mainwin);

    if (!mainwin->state->error) futer_is_now();
    else eprintf("error :( mainwin: %d\n", mainwin->state->error);
}
