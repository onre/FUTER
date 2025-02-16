#pragma once

#include <stdint.h>

#include "hpgl.h"

typedef struct scaler_resolution {
    int16_t width;
    int16_t height;
} scaler_resolution;

typedef struct scaler_settings {
    scaler_resolution in;
    scaler_resolution out;
    int base_factor;
    int x_factor;
    int y_factor;
    int x_correction; /* for 100 */
    int y_correction; /* ditto */
    int x_final;
    int y_final;
} scaler_settings;

void scaler_init(void);
void scaler_set_in(int16_t, int16_t);
void scaler_set_out(int16_t, int16_t);
void scaler_point_to_out(point *);
uint16_t scaler_x_to_out_x(uint16_t);
uint16_t scaler_y_to_out_y(uint16_t);
void scaler_calculate_lut(void);

#define SCALER_STATE_IN_SET         1
#define SCALER_STATE_OUT_SET        (1 << 1)
#define SCALER_STATE_LUT_CALCULATED (1 << 2)
#define SCALER_STATE_READY                                             \
    (SCALER_STATE_IN_SET | SCALER_STATE_OUT_SET                        \
     | SCALER_STATE_LUT_CALCULATED)
