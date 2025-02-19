#pragma once

#include <stdint.h>

#include "hpgl.h"

#define HERSHEY_DATA_DIR      "./"

#define HERSHEY_END_OF_STRING 0xffff
#define HERSHEY_SPACE         0xfffe

/**
 * ...but why? ...
 */

typedef struct hershey_glyph {
    uint16_t index; /* columns 0-4 */
    uint8_t nverts; /* 5-7 */
    int8_t left;    /* 8 */
    int8_t right;   /* 9 */
    point **verts;
    path **paths;
    int npaths;
    int8_t extent_width;
    int8_t extent_height;
} hershey_glyph;

typedef struct hershey_font {
    char *filename;
    hershey_glyph **glyphs;
    hershey_glyph **bychar;
    uint16_t nglyphs;
} hershey_font;

void hershey_create_paths(hershey_glyph *glyfp);
void hershey_init(char *fontfile);
void hershey_glyph_print_info_by_index(uint16_t index);
void hershey_glyph_print_info(hershey_glyph *glyfp);
path **hershey_glyph_get_paths_by_index(uint16_t index);
hershey_glyph *hershey_glyph_get_by_index(uint16_t index);
