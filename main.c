#include <stdio.h>
#include <unistd.h>

#include "hpgl.h"
#include "x11.h"

int main(void) {
    hpgl_read_file("test.hpgl");

    init_window(1024, 576);

    draw_paths();

    pause();
}
