#include "futer/futer.h"
#include "futer/futypes.h"
#include "futer/fucros.h"
#include "futer/os.h"
#include "futer/font.h"

#include "futer/transmogrify.h"

#define NLINES  1
#define NPOINTS 3

int main(int argc, char **argv) {
    futer_transmogrifier_chain_t *chainp;
    futer_polyline_t *polylinep, *opolylinep;
    futer_primitives_t *primp, *outprimp;
    futer_millis start, end;

    srandom(time(NULL));

#if 1
    primp = futer_primitives_new(NLINES);

    for (int i = 0; i < NLINES; i++) {
        polylinep = futer_polyline_new(NPOINTS);
        for (int j = 0; j < NPOINTS; j++) {
            futer_polyline_add_point(
                polylinep,
                (random() & 0xff) - (random() & 0x1ff),
                (random() & 0xff) - (random() & 0x1ff)
            );
        }
        futer_primitives_add(primp, (futer_primitive *) polylinep);
    }
#else
    futer_init("test");

    uint32_t asdf = 123;

    primp         = futer_render_text_better(
        futer_string_new(FUTER_IPSUM), futer_font_get_by_index(1), 0, 1
    );
#endif
    start  = millis();

    chainp = futer_transmogrifier_chain_new(primp);
#if 0
    chainp
        /*        ->MOGRIFY(random, 0, 0) */
        ->MOGRIFY(print, 0, 0)
        ->MOGRIFY(offset, -100, +300)
        /* ->MOGRIFY(print, 0, 0) */
        /* ->MOGRIFY(scale, 0x100, 0x100) */
        ->MOGRIFY(print, 0, 0);
    ;
#endif
    futer_transmogrifier_chain_add(
        chainp,
        FUTER_TRANSMOGRIFIER_PRINT,
        (futer_transmogrifier_arg_t) 0,
        (futer_transmogrifier_arg_t) 0
    );
    futer_transmogrifier_chain_add(
        chainp,
        FUTER_TRANSMOGRIFIER_OFFSET,
        (futer_transmogrifier_arg_t) 10,
        (futer_transmogrifier_arg_t) -10
    );
    futer_transmogrifier_chain_add(
        chainp,
        FUTER_TRANSMOGRIFIER_PRINT,
        (futer_transmogrifier_arg_t) 0,
        (futer_transmogrifier_arg_t) 0
    );
    futer_transmogrifier_chain_add(
        chainp,
        FUTER_TRANSMOGRIFIER_SCALE,
        (futer_transmogrifier_arg_t) 0x9f,
        (futer_transmogrifier_arg_t) 0x21
    );
    futer_transmogrifier_chain_add(
        chainp,
        FUTER_TRANSMOGRIFIER_PRINT,
        (futer_transmogrifier_arg_t) 0,
        (futer_transmogrifier_arg_t) 0
    );
    futer_transmogrifier_chain_run(chainp);

    end = millis();


    return 0;
}
