#include "flucky-luke.h"
#include "scaler.h"
#include "hpgl.h"

/**
 * a scaler.
 *
 * scaler has two sets of extents. input extents and output extents, of which
 * output extents can be dynamic. then it produces coordinates according to
 * output extents. additionally it can do aspect ratio correction on both axis.
 *
 */

scaler_state *scaler_init(scaler_state *statep) {
    if (!statep->base_factor)
        statep->base_factor = 100;

    if (!statep->x_correction)
        statep->x_correction = 100;
    if (!statep->y_correction)
        statep->y_correction = 100;
    if (!statep->preserve_aspect_ratio)
	statep->preserve_aspect_ratio = SCALER_PRESERVE_X;

    statep->state = 0;
    return statep;
}

scaler_state *scaler_set_x_correction(scaler_state *statep,
                                      int x_correction) {
    statep->x_correction = x_correction;
    return statep;
}

scaler_state *scaler_set_y_correction(scaler_state *statep,
                                      int y_correction) {
    statep->y_correction = y_correction;
    return statep;
}

scaler_state *scaler_set_in(scaler_state *statep, int16_t width,
                            int16_t height) {
    statep->in.width  = width;
    statep->in.height = height;
    statep->state |= SCALER_STATE_IN_SET;
    return statep;
}

scaler_state *scaler_set_out(scaler_state *statep, int16_t width,
                             int16_t height) {
    statep->out.width  = width;
    statep->out.height = height;

    statep->state |= SCALER_STATE_OUT_SET;

    if (statep->state & SCALER_STATE_IN_SET)
        return scaler_calculate_lut(statep);
    return statep;
}

scaler_state *scaler_calculate_lut(scaler_state *statep) {
    if (!(statep->state
          & (SCALER_STATE_IN_SET | SCALER_STATE_OUT_SET))) {
        eprintf(
            "scaler_calculate_lut(): in & out need to be set first!\n");
        return statep;
    }

    eprintf("scaler_calculate_lut(): recalc\n");

    if (statep->xlut)
        free(statep->xlut);
    if (statep->ylut)
        free(statep->ylut);

    statep->xlut     = calloc(sizeof(int16_t), statep->in.width);
    statep->ylut     = calloc(sizeof(int16_t), statep->in.height);

    statep->x_factor = (statep->in.width * 100) / statep->out.width;
    statep->y_factor = (statep->in.height * 100) / statep->out.height;
    if (statep->preserve_aspect_ratio == SCALER_PRESERVE_X) 
        statep->y_factor = statep->x_factor;
    else if (statep->preserve_aspect_ratio == SCALER_PRESERVE_Y) 
        statep->x_factor = statep->y_factor;

    statep->x_final  = statep->x_factor * 100 / statep->x_correction;
    statep->y_final  = statep->y_factor * 100 / statep->y_correction;

    if (!statep->x_final) {
        eprintf("scaler_calculate_lut(): x_final == 0\n");
        return statep;
    }
    if (!statep->y_final) {
        eprintf("scaler_calculate_lut(): y_final == 0\n");
        return statep;
    }

    for (int16_t i = 0; i < statep->in.width; i++)
        *(statep->xlut + i) =
            (int16_t) ((i * statep->base_factor) / statep->x_final);

    for (int16_t i = 0; i < statep->in.height; i++)
        *(statep->ylut + i) =
            (int16_t) ((i * statep->base_factor) / statep->y_final);

    statep->state |= SCALER_STATE_LUT_CALCULATED;
    return statep;
}

uint16_t scaler_x_to_out_x(scaler_state *statep, int16_t inx) {
    if (!(statep->state & SCALER_STATE_READY))
	eprintf("scaler_x_to_out_x(%d): not ready yet!\n", inx);

    if (inx >= statep->in.width) {
        eprintf("scaler_x_to_out_x(%d): out of bounds\n", inx);
	return 0;
    }

    return *(statep->xlut + statep->x_offset + inx);
}

uint16_t scaler_y_to_out_y(scaler_state *statep, int16_t iny) {
    if (!(statep->state & SCALER_STATE_READY))
	eprintf("scaler_y_to_out_y(%d): not ready yet!\n", iny);

    if (iny >= statep->in.width) {
        eprintf("scaler_y_to_out_y(%d): out of bounds\n", iny);
	return 0;
    }

    return *(statep->ylut + statep->x_offset + iny);
}

void scaler_point_to_out(scaler_state *statep, point *p) {
    int sx, sy;

    sx = (p->x * statep->base_factor)
         / (statep->x_factor * 100 / statep->x_correction);
    sy = (p->y * statep->base_factor)
         / (statep->y_factor * 100 / statep->y_correction);

    p->x = (int16_t) sx;
    p->y = (int16_t) sy;
}
