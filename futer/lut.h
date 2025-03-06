#pragma once

#include "futer.h"

typedef enum futer_lut_type_enum {
    FUTER_LUT_LIN,
    FUTER_LUT_LOG,
} futer_lut_type_enum;

typedef struct futer_uint8_lut_state {
    uint8_t factor;
    uint8_t values[0x100];
} futer_uint8_lut_state;

typedef struct futer_int16_lut_state {
    uint8_t factor;
    int16_t values[0x10000];
} futer_int16_lut_state;

typedef struct futer_int32_lut_state {
    uint8_t factor;
    int32_t **values;
} futer_int32_lut_state;

futer_uint8_lut_state *futer_uint8_lut_init(uint8_t factor);
futer_int16_lut_state *futer_int16_lut_init(uint8_t factor);
futer_int32_lut_state *futer_int32_lut_init(uint8_t factor);
void futer_uint8_lut_print(futer_uint8_lut_state *state);
void *futer_lut_manager(uint8_t width, uint8_t factor,
                        futer_lut_type_enum type);

#define LUT8(__lut, __val)                                             \
    (__val < 0 ? (__lut->values[__val * -1] * -1)                      \
               : __lut->values[__val])
