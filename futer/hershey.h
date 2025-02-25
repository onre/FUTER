#pragma once

#include <stdint.h>

#include "futer.h"

#define HERSHEY_DATA_DIR      "./"

#define HERSHEY_END_OF_STRING 0xffff
#define HERSHEY_SPACE         0xfffe

#define HERSHEY_SPACE_WIDTH   16

/**
 * ...but why? ...
 */

typedef struct hershey_index_data {
    uint16_t index;
    const char *desc;
} hershey_index_data;

typedef struct futer_font_hershey_glyph {
    uint16_t index; /* columns 0-4 */
    /* vertices */
    uint8_t nverts; /* 5-7 */
    uint8_t averts;
    futer_point **verts;
    uint8_t nsegs;
    uint8_t *seglens;
    /* extents */
    int8_t left;  /* 8 */
    int8_t right; /* 9 */
    int8_t up;
    int8_t down;
    int8_t extent_width;
    int8_t extent_height;
    /* futer bits and pieces */
    futer_polyline **polylines;
    int npolylines;
    int apolylines;
    char *desc;
} futer_font_hershey_glyph;

extern const futer_font_hershey_glyph *futer_font_hershey_space,
    *futer_font_hershey_end_of_string;

typedef struct futer_font_hershey {
    char *filename;
    futer_font_hershey_glyph **glyphs;
    futer_font_hershey_glyph **bychar;
    uint16_t nglyphs;
} futer_font_hershey;

void futer_font_hershey_calc_polylines(futer_font_hershey_glyph *glyfp);
void futer_font_hershey_init(char *fontfile);
void futer_font_hershey_glyph_print_info_by_index(uint16_t index);
void futer_font_hershey_glyph_print_info(
    futer_font_hershey_glyph *glyfp);
futer_polyline **
futer_font_hershey_glyph_get_paths_by_index(uint16_t index);
futer_font_hershey_glyph *
futer_font_hershey_glyph_get_by_index(uint16_t index);
futer_font_hershey *futer_font_hershey_get(void);


futer_font_hershey_glyph **
futer_render_text_utf8_to_hershey(futer_string *text);
futer_size *futer_render_text_hershey_get_extents(futer_string *text,
                                                  uint16_t scale);
futer_primitives *futer_render_text_hershey(futer_string *text,
                                            xcb_gcontext_t *pen,
                                            uint16_t scale, int16_t x,
                                            int16_t y);
