#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"
#include "serial.h"
#include "u.h"
#include "ubject.h"
#include "scaler.h"

int main(int argc, char **argv) {
    x11win *mainwin;
#if 0
    ser_init();

    if (scope_init()) {
	exit (-1);
    }
#endif
    u_init(argc, argv);

    u_repl();
#if 0

    if (!send_cmd(CPL_CMD_QUERY_PRINT))
        read_to_print_buffer();

    save_print_buffer("print.hpgl");
#endif
#if 0
    
    hpgl_init();

    // hpgl_parse(printbuf, printbuflen);

    
    hpgl_read_file("print.hpgl");

    
    //x11_init_window(640, 544);

    mainwin = calloc(1, sizeof(x11win));

    mainwin->width = 1024;
    mainwin->height = 1024;
    
    x11_init_window(mainwin);

    xw_map(mainwin);
    xw_set_title(mainwin, "kissat koiria yms jne");
    
    hpgl_set_scaler(mainwin->scaler);
    
    xw_run(mainwin);

#if 0
    if (!send_cmd(CPL_CMD_STATUS))
        print_response();
#endif
#endif
}
