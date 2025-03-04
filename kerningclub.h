#pragma once

#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#define _progstate ((kerningclubstate_t *) futer->prog->state)

typedef struct kerningclub_state_t {
    futer_canvas *glyphcanvas;
    futer_grid *glyphgrid;

    futer_button *render;

    futer_button *zoomin;
    futer_button *zoomout;

    futer_button *quit;
} kerningclub_state_t;
