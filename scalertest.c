#include "os.h"
#include "scaler.h"
#include "hpgl.h"

int main(int argc, char **argv) {
    point p;
    p.x = 572;
    p.y = 174;
    scaler_init();
    scaler_set_in(1024, 768);
    scaler_set_out(1920, 1080);
    printf("before:  %d, %d\n", p.x, p.y);
    scaler_point_to_out(&p);
    printf("after:  %d, %d\n", p.x, p.y);
    printf("after2: %d, %d\n", scaler_x_to_out_x(572), scaler_y_to_out_y(174));
}
