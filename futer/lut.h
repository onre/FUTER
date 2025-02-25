#pragma once

#include "futer.h"

typedef struct futer_uint8_lut_state {
    uint8_t factor;
    uint8_t values[0x100];
} futer_uint8_lut_state;

futer_uint8_lut_state *futer_uint8_lut_init(uint8_t factor);
void futer_uint8_lut_print(futer_uint8_lut_state *state);
void *futer_lut_manager(uint8_t width, uint8_t factor);

#define LUT8(__lut, __val) (__val < 0 ? (__lut->values[__val * -1] * -1) : __lut->values[__val])
