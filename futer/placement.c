#include "futer.h"
#include "futypes.h"
#include "fucros.h"


futer_placement_t *futer_placement_copy(futer_placement_t *srcfpp) {
    futer_placement_t *fpp;

    calloc_and_check(fpp, 1, sizeof(futer_placement_t));

    OF_FUTYPE(fpp, FUTYPE_PLACEMENT);

    fpp->x_origin        = srcfpp->x_origin;
    fpp->y_origin        = srcfpp->y_origin;
    fpp->horiz_placement = srcfpp->horiz_placement;
    fpp->vert_placement  = srcfpp->vert_placement;

    return fpp;
}

futer_placement_t *
futer_placement_new(futer_placement_mode_enum mode,
                    futer_coordinate_x_origin_enum x_origin,
                    futer_coordinate_y_origin_enum y_origin,
                    futer_placement_gravitational_h_enum h_place,
                    futer_placement_gravitational_v_enum v_place) {
    futer_placement_t *placementp;

    calloc_and_check(placementp, 1, sizeof(futer_placement_t));

    OF_FUTYPE(placementp, FUTYPE_PLACEMENT);

    placementp->mode     = mode ? mode : FUTER_PLACEMENT_ABSOLUTE;
    placementp->x_origin = x_origin ? x_origin : FUTER_X_ORIGIN_LEFT;
    placementp->y_origin = y_origin ? y_origin : FUTER_Y_ORIGIN_TOP;
    placementp->horiz_placement = h_place ? h_place : FUTER_POS_H_LEFT;
    placementp->vert_placement  = v_place ? v_place : FUTER_POS_V_TOP;

    return placementp;
}
