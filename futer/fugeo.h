#pragma once

#include <stdint.h>
#include "futypes.h"
#include "funum.h"

/**
 * attempts at dimensions.
 */
typedef struct futer_size_t {
    FU_TYPED;
    uint16_t width;
    uint16_t height;
    uint16_t eff_width;
    uint16_t eff_height;
} futer_size_t;

typedef struct futer_offset {
    FU_TYPED;
    int16_t xoff;
    int16_t yoff;
} futer_offset;

typedef struct futer_corner_position_t {
    futer_corner_t which;
    futer_coordinate_x_origin_enum x_origin;
    futer_coordinate_y_origin_enum y_origin;
} futer_corner_position_t;

typedef struct futer_position_t {
    FU_TYPED;
    int16_t x;
    int16_t y;

    int16_t eff_x;
    int16_t eff_y;
} futer_position_t;

typedef struct futer_placement_t {
    FU_TYPED;

    futer_coordinate_x_origin_enum x_origin;
    futer_coordinate_y_origin_enum y_origin;

    futer_placement_gravitational_h_enum horiz_placement;
    futer_placement_gravitational_v_enum vert_placement;

    futer_placement_mode_enum mode;

    futer_corner_position_t *corners[4];
} futer_placement_t;
