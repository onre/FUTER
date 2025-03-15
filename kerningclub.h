#pragma once

#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#define INITIAL_ZOOM 4

#if 0
#define GRID_WIDTH  (1024 + 512)
#define GRID_HEIGHT 1024
#else
#define GRID_WIDTH  8192
#define GRID_HEIGHT 8192
#endif
#define GRID_SCALE   16
#define GRID_H_LINES (GRID_WIDTH / GRID_SCALE)
#define GRID_V_LINES (GRID_HEIGHT / GRID_SCALE)
#define GRID_SUBDIV  2

#define _progstate   ((kerningclubstate_t *) futer->prog->state)

typedef struct kerningclub_state_t {
    uint8_t line_width;
    futer_canvas *glyphcanvas;
    futer_drawable_grid_t *glyphgrid;

    futer_button *render;

    futer_button *magnify_minus;
    futer_button *magnify_zero;
    futer_button *magnify_plus;

    futer_button *line_width_plus;
    futer_button *line_width_minus;

    futer_button *scale_minus;
    futer_button *scale_plus;

    futer_button *next_font;
    futer_button *previous_font;

    futer_button *quit;

    uint8_t font_index;
    futer_font_hershey_t *font;

    uint8_t scale;

    futer_drawable_simpletext_t *info;
    futer_drawable_simpletext_t *font_name;

    futer_drawable_simpletext_t *lorem;

} kerningclub_state_t;

void render_cb(void *p, futer_event_t *fep);
void linewidthplus_cb(void *p, futer_event_t *fep);
void linewidthminus_cb(void *p, futer_event_t *fep);
void update(kerningclub_state_t *state);
void info_cb(void *p, futer_binding_t *bip);
void next_font_cb(void *p, futer_event_t *fep);
void previous_font_cb(void *p, futer_event_t *fep);
void font_name_cb(void *p, futer_binding_t *bip);
void scale_plus_cb(void *p, futer_event_t *fep);
void scale_minus_cb(void *p, futer_event_t *fep);
