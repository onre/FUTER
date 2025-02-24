#pragma once

#include <stdint.h>

#include "hpgl.h"

typedef struct scaler_resolution {
    int16_t width;
    int16_t height;
} scaler_resolution;

typedef struct scaler_state {
    scaler_resolution in;
    scaler_resolution out;
    int base_factor;
    int x_factor;
    int y_factor;
    int x_correction; /* for 100 */
    int y_correction; /* ditto */
    int x_final;
    int y_final;
    int16_t *xlut;
    int16_t *ylut;
    int state;
    int16_t x_offset;
    int16_t y_offset;
    int preserve_aspect_ratio;
} scaler_state;

scaler_state *scaler_init(scaler_state *);
scaler_state *scaler_set_in(scaler_state *, int16_t, int16_t);
scaler_state *scaler_set_out(scaler_state *, int16_t, int16_t);
void scaler_point_to_out(scaler_state *, point *);
uint16_t scaler_x_to_out_x(scaler_state *, int16_t);
uint16_t scaler_y_to_out_y(scaler_state *, int16_t);
scaler_state *scaler_calculate_lut(scaler_state *);

#define SCALER_STATE_IN_SET         1
#define SCALER_STATE_OUT_SET        (1 << 1)
#define SCALER_STATE_LUT_CALCULATED (1 << 2)
#define SCALER_STATE_READY                                             \
    (SCALER_STATE_IN_SET | SCALER_STATE_OUT_SET                        \
     | SCALER_STATE_LUT_CALCULATED)

#define SCALER_PRESERVE_NONE 0
#define SCALER_PRESERVE_X    1
#define SCALER_PRESERVE_Y    2
