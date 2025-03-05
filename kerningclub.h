#pragma once

#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#define _progstate ((kerningclubstate_t *) futer->prog->state)

typedef struct kerningclub_state_t {
    uint8_t lineweight;
    futer_canvas *glyphcanvas;
    futer_grid *glyphgrid;

    futer_button *render;

    futer_button *zoomin;
    futer_button *zoomout;

    futer_button *linewidthplus;
    futer_button *linewidthminus;

    futer_button *quit;

    futer_font_hershey_t *font;

    futer_drawable_simpletext_t *info;
} kerningclub_state_t;

void render_cb(void *p, futer_event *fep);
void linewidthplus_cb(void *p, futer_event *fep);
void linewidthminus_cb(void *p, futer_event *fep);
void update(kerningclub_state_t *state);
void info_cb(void *p, futer_binding_t *bip);
