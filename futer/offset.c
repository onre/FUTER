#include "futer.h"
#include "futypes.h"
#include "fucros.h"

futer_offset *futer_offset_new(int16_t xoff, int16_t yoff) {
    futer_offset *ret;

    calloc_and_check(ret, 1, sizeof(futer_offset));

    OF_FUTYPE(ret, FUTYPE_OFFSET);

    ret->xoff = xoff;
    ret->yoff = yoff;

    return ret;
}
