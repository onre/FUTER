#include "flucky-luke.h"
#include "scaler.h"
#include "hpgl.h"

/**
 * scaler.
 *
 * scaler has two sets of extents. input extents and output extents, of which
 * output extents can be dynamic. then it produces coordinates according to
 * output extents. additionally it can do aspect ratio correction on both axis.
 *
 * (inwidth * 100) / outwidth = factor
 * inx * 100 / (factor * 100 / correction) = outx
 * 
 *
 */

static int16_t *xlut, *ylut;
static scaler_settings settings;
static int scaler_state;

void scaler_init(void) {
    memset(&settings, 0, sizeof(scaler_settings));
    settings.base_factor = 100;

    settings.x_correction = 100;
    settings.y_correction = 100;
    scaler_state = 0;
}

void scaler_set_x_correction(int x_correction) {
    settings.x_correction = x_correction;
}

void scaler_set_y_correction(int y_correction) {
    settings.y_correction = y_correction;
}

void scaler_set_in(int16_t width, int16_t height) {
    settings.in.width = width;
    settings.in.height = height;
    scaler_state |= SCALER_STATE_IN_SET;
}

void scaler_set_out(int16_t width, int16_t height) {
    settings.out.width = width;
    settings.out.height = height;

    scaler_state |= SCALER_STATE_OUT_SET;

    if (scaler_state & SCALER_STATE_IN_SET)
	scaler_calculate_lut();
}

void scaler_calculate_lut(void) {
    if (!(scaler_state
          & (SCALER_STATE_IN_SET | SCALER_STATE_OUT_SET))) {
	eprintf("scaler_calculate_lut(): in & out need to be set first!\n");
	return;
    }

    eprintf("scaler_calculate_lut(): recalc\n");
    
    if (xlut)
	free(xlut);
    if (ylut)
	free(ylut);

    xlut = calloc(sizeof(int16_t), settings.in.width);
    ylut = calloc(sizeof(int16_t), settings.in.height);

    settings.x_factor = (settings.in.width * 100) / settings.out.width;
    settings.y_factor = (settings.in.height * 100) / settings.out.height;

    settings.x_final = settings.x_factor * 100 / settings.x_correction;
    settings.y_final = settings.y_factor * 100 / settings.y_correction;

    if (!settings.x_final) {
        eprintf("scaler_calculate_lut(): x_final == 0\n");
	return;
    }
    if (!settings.y_final) {
        eprintf("scaler_calculate_lut(): y_final == 0\n");
	return;
    }

    for (int16_t i = 0; i < settings.in.width; i++)
	*(xlut + i) = (int16_t) ((i * settings.base_factor) / settings.x_final);

    for (int16_t i = 0; i < settings.in.height; i++)
	*(ylut + i) = (int16_t) ((i * settings.base_factor) / settings.y_final);

    scaler_state |= SCALER_STATE_LUT_CALCULATED;
}

uint16_t scaler_x_to_out_x(uint16_t inx) {
    if (inx < settings.in.width && (scaler_state & SCALER_STATE_READY))
	return *(xlut + inx);
    eprintf("scaler_x_to_out_x(): not ready yet!\n");
    return 0;
}

uint16_t scaler_y_to_out_y(uint16_t iny) {
    if (iny < settings.in.height && (scaler_state & SCALER_STATE_READY))
	return *(ylut + iny);
    eprintf("scaler_y_to_out_y(): not ready yet!\n");
    return 0;
}

void scaler_point_to_out(point *p) {
    int sx, sy;

    sx = (p->x * settings.base_factor) / (settings.x_factor * 100 / settings.x_correction);
    sy = (p->y * settings.base_factor) / (settings.y_factor * 100 / settings.y_correction);

    p->x = (int16_t) sx;
    p->y = (int16_t) sy;
}
