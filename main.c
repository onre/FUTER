#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"
#include "serial.h"
#include "ui.h"
#include "ubject.h"

int main(void) {
#if 0
    ser_init();

    if (scope_init()) {
	exit (-1);
    }
#endif

    ubjinit();

    ui_init();
    ui_loop();

#if 0    

    if (!send_cmd(CPL_CMD_QUERY_PRINT))
        read_to_print_buffer();

    save_print_buffer("print.hpgl");
    
    hpgl_init();

    hpgl_read_file("print.hpgl");
    
    // hpgl_parse(printbuf, printbuflen);

    x11_init_window(640, 544);
    x11_draw();

    x11_deinit();

    if (!send_cmd(CPL_CMD_STATUS))
        print_response();
#endif
}
