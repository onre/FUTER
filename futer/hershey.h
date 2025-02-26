#pragma once

#include <stdint.h>
#include <unistd.h>
#include "futypes.h"

#define HERSHEY_DATA_DIR      "./"

#define HERSHEY_END_OF_STRING 0xffff
#define HERSHEY_SPACE         0xfffe

#define HERSHEY_SPACE_WIDTH   16

typedef uint32_t xcb_gcontext_t;

/**
 * ...but why? ...
 */

#define NCCLASS 4
#define NFAMILY 7
#define NSCRIPT 9
#define NSIZE   3

static const char *hershey_cclass_keywords[NCCLASS] = {
    "--",
    "LC",
    "NUMERALS",
    "UC",
};
static const char *hershey_family_keywords[NFAMILY] = {
    "--",     "CARTOGRAPHIC", "COMPLEX", "DUPLEX",
    "GOTHIC", "SIMPLEX",      "TRIPLEX",
};
static const char *hershey_script_keywords[NSCRIPT] = {
    "--",      "CYRILLIC", "ENGLISH", "GERMAN", "GREEK",
    "ITALIAN", "ITALIC",   "ROMAN",   "SCRIPT",
};
static const char *hershey_size_keywords[NSIZE] = {
    "--",
    "INDEX",
    "PRIN",
};

typedef struct hershey_class_specifier_t {
    enum {
        HERSHEY_CLASS_NONE,
        HERSHEY_CLASS_LC,
        HERSHEY_CLASS_NUMERALS,
        HERSHEY_CLASS_UC,
    } cclass;
    enum {
        HERSHEY_FAMILY_NONE,
        HERSHEY_FAMILY_CARTOGRAPHIC,
        HERSHEY_FAMILY_COMPLEX,
        HERSHEY_FAMILY_DUPLEX,
        HERSHEY_FAMILY_GOTHIC,
        HERSHEY_FAMILY_SIMPLEX,
        HERSHEY_FAMILY_TRIPLEX,
    } family;
    enum {
        HERSHEY_SCRIPT_NONE,
        HERSHEY_SCRIPT_CYRILLIC,
        HERSHEY_SCRIPT_ENGLISH,
        HERSHEY_SCRIPT_GERMAN,
        HERSHEY_SCRIPT_GREEK,
        HERSHEY_SCRIPT_ITALIAN,
        HERSHEY_SCRIPT_ITALIC,
        HERSHEY_SCRIPT_ROMAN,
        HERSHEY_SCRIPT_SCRIPT
    } script;
    enum {
        HERSHEY_SIZE_NONE,
        HERSHEY_SIZE_INDEX,
        HERSHEY_SIZE_PRIN
    } size;
} hershey_class_specifier_t;

typedef struct hershey_class_map_t {
    uint16_t from;
    uint16_t to;
    uint16_t nentries;
    hershey_class_specifier_t spec;
    char *desc;
} hershey_class_map_t;

typedef struct hershey_unicode_map_t {
    uint16_t i;
    uint16_t u16;
    uint16_t u8;
} hershey_unicode_map_t;

typedef struct hershey_index_t {
    uint16_t index;
    const char *desc;
} hershey_index_t;

typedef struct futer_font_hershey_glyph {
    uint16_t index; /* columns 0-4 */
    /* TODO: make own struct of these and free() after reading in */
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
    enum {
        FUTER_GLYPH_NORMAL,
        FUTER_GLYPH_SPACE,
        FUTER_GLYPH_END_OF_STRING,
        FUTER_GLYPH_UNMAPPED,
    } type;
    char *desc;
} futer_font_hershey_glyph;

extern futer_font_hershey_glyph *futer_font_hershey_space,
    *futer_font_hershey_end_of_string, *futer_font_hershey_unmapped;

typedef struct futer_font_hershey {
    char *filename;
    futer_font_hershey_glyph **glyphs;
    uint16_t nglyphs;
} futer_font_hershey;

typedef struct futer_font_hershey_class {
    const hershey_class_specifier_t *spec;
    futer_font_hershey_glyph **glyphs;
    size_t nglyphs;
} futer_font_hershey_class;

typedef struct futer_font_hershey_superclass {
    futer_font_hershey_class *uc;
    futer_font_hershey_class *lc;
    futer_font_hershey_class *numerals;
    futer_font_hershey_class *rest;
    char *name;
    int8_t em;
} futer_font_hershey_superclass;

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
futer_font_hershey_superclass *
futer_font_hershey_superclass_get_by_index(uint16_t n);

/**
 * render_text.c rendering api
 */
futer_size *
futer_render_text_get_extents(futer_string *text,
                              futer_font_hershey_superclass *font,
                              uint16_t scale);
futer_primitives *futer_render_text(futer_string *text,
                                    futer_font_hershey_superclass *font,
                                    xcb_gcontext_t *pen, uint16_t scale,
                                    int16_t x, int16_t y);

futer_font_hershey_glyph **
futer_render_text_utf8_to_glyphpp(futer_string *text,
                                  futer_font_hershey_superclass *font);
