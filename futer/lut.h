#pragma once

#include "futer.h"
#include "futypes.h"

futer_uint8_lut_state *futer_uint8_lut_init(uint8_t factor);
futer_int16_lut_state *futer_int16_lut_init(uint8_t factor);
futer_int32_lut_state *futer_int32_lut_init(uint8_t factor);
void futer_uint8_lut_print(futer_uint8_lut_state *state);
void *futer_lut_manager(
    uint8_t width, uint8_t factor, futer_lut_type_enum type
);

#define LUT8(__lut, __val)                        \
    (__val < 0 ? (__lut->values[__val * -1] * -1) \
               : __lut->values[__val])


#define _XLUT16(_x) (xlut ? xlut->values[(uint16_t) _x] : _x)
#define _YLUT16(_y) (ylut ? ylut->values[(uint16_t) _y] : _y)
