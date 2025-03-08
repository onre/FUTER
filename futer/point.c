#include "futer.h"
#include "futypes.h"
#include "fucros.h"


futer_point *futer_point_new(int16_t x, int16_t y) {
    futer_point *ret;

    calloc_and_check(ret, 1, sizeof(futer_point));

    ret->x = x;
    ret->y = y;

    return ret;
}
