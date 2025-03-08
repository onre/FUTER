#include "futer.h"
#include "futypes.h"
#include "fucros.h"


futer_size_t *futer_size_new(uint16_t width, uint16_t height) {
    futer_size_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_size_t));

    OF_FUTYPE(ret, FUTYPE_SIZE);

    ret->width  = width;
    ret->height = height;

    return ret;
}
