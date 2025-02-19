#include "flucky-luke.h"
#include "os.h"
#include "hershey.h"
#include "x11.h"


/**
 * occidental ascii caps 88 onwards
 * non-caps 166 onwards
 * then alpha beta gamma delta etc
 * 251 onwards numbers 0123456789.,:;!?'"degree@/()|-+=x*smalldot`'arrow#&¤
 * 
 */

int main(int argc, char **argv) {
    x11win *mainwin;
    int idx, xoff, yoff, first, last;

    hershey_init(NULL);
    
#if 0
    if (argc == 2)
        font = hershey_load_file(argv[1]);
    else
#endif

    mainwin         = calloc(1, sizeof(x11win));

    mainwin->width  = 1024;
    mainwin->height = 1024;
    xw_init(mainwin);
    xw_check_for_error(mainwin);
#if 1
    xoff = 0;
    yoff = 0;

    if (argc == 3) {
	first = atoi(argv[1]);
	last = atoi(argv[2]);
        if (first > last) {
	    eprintf("first must be smaller than last\n");
	    exit(-1);
        }
    } else {
	first = 0;
	last = 256;
    }

    for (int i = first; i < last; i++) {
	hershey_glyph *glyfp;

	glyfp = hershey_glyph_get_by_index(i);
        xw_set_paths(mainwin, glyfp->paths, 0x4f, xoff,
                     yoff);
        xoff += glyfp->extent_width + 1;
        if (xoff > mainwin->width - 128) {
            xoff = 0;
            yoff += 64;
        }
    }


    /*xw_set_paths(mainwin, hershey_render("A123454321A", 32), 0x8f, 0,
      128); */
#endif
    xw_map(mainwin);
    xw_set_title(mainwin, "vector font madness");

    mainwin->scaler->x_offset = 16;
    mainwin->scaler->y_offset = 40;
    scaler_set_in(mainwin->scaler, 1024, 1024);

    xw_run(mainwin);

    exit(0);
}
