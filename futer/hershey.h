#pragma once

/**
 *
 * The Hershey vector font set is among the great accomplishments of humanity.
 *
 *
 *  "There are 1377 characters in the Hershey set, each of which is
 *  assigned a number between 1 and 3296. The characters are described
 *  as Uniplex, duplex, or triplex according to the number of parallel
 *  strokes used in the construction of the character. The description
 *  as simplex, complex, or gothic, indicates the extent to which the
 *  characters contain tapered segments. Three sizes of characters are
 *  available: the principal or normal size (21 raster units
 *  high. em=32). the indexical size (13 raster units high, em=21), and
 *  the cartographic size (9 raster Units high)" - Wolcott 1976
 *
 *
 * Quoting https://web.mit.edu/ghostscript/www/Hershey.htm ...
 *
 *
 *  The three sizes are coded with particular base line (bottom of a capital
 *  letter) and cap line (top of a capital letter) values for 'y':
 *
 *      Size            Base Line       Cap Line
 *
 *      Very Small         -5              +4
 *      Small              -6              +7
 *      Normal             -9              +12
 *
 *  (Note: some glyphs in the 'Very Small' fonts are actually 'Small')
 *
 *
 *
 */


#include <stdint.h>
#include <unistd.h>

#include "futypes.h"

#define HERSHEY_DATA_DIR      "./"

#define HERSHEY_END_OF_STRING 0xffff
#define HERSHEY_SPACE         0xfffe

#define HERSHEY_SPACE_WIDTH   16

typedef uint32_t xcb_gcontext_t;

typedef enum hershey_font_style_enum_t {
    HERSHEY_STYLE_NONE,
    HERSHEY_STYLE_ROMAN,
    HERSHEY_STYLE_GREEK,
    HERSHEY_STYLE_ITALIC,
    HERSHEY_STYLE_SCRIPT,
    HERSHEY_STYLE_CYRILLIC,
    HERSHEY_STYLE_GERMAN,
    HERSHEY_STYLE_ENGLISH,
    HERSHEY_STYLE_ITALIAN,
} hershey_font_style_enum_t;

typedef enum hershey_font_stroke_enum_t {
    HERSHEY_STROKE_NONE,
    HERSHEY_STROKE_UNIPLEX,
    HERSHEY_STROKE_DUPLEX,
    HERSHEY_STROKE_TRIPLEX,
} hershey_font_stroke_enum_t;

typedef enum hershey_font_taper_enum_t {
    HERSHEY_TAPER_NONE,
    HERSHEY_TAPER_SIMPLEX,
    HERSHEY_TAPER_COMPLEX,
    HERSHEY_TAPER_GOTHIC
} hershey_font_taper_enum_t;

typedef enum hershey_font_size_enum_t {
    HERSHEY_SIZE_NONE,
    HERSHEY_SIZE_PRINCIPAL,
    HERSHEY_SIZE_INDEXICAL,
    HERSHEY_SIZE_CARTOGRAPHICAL,
} hershey_font_size_enum_t;

typedef enum hershey_font_character_class_enum_t {
    HERSHEY_CCLASS_NONE,
    HERSHEY_CCLASS_LC,
    HERSHEY_CCLASS_UC,
    HERSHEY_CCLASS_NUMERAL,
    HERSHEY_CCLASS_OTHER,
} hershey_font_character_class_enum_t;

typedef struct hershey_font_style_t {
    const hershey_font_style_enum_t style;
    const char *keyword;
    const char *desc;
} hershey_font_style_t;

typedef struct hershey_font_stroke_t {
    const hershey_font_stroke_enum_t stroke;
    const char *keyword;
    const char *desc;
} hershey_font_stroke_t;

typedef struct hershey_font_taper_t {
    const hershey_font_taper_enum_t taper;
    const char *keyword;
    const char *desc;
} hershey_font_taper_t;

typedef struct hershey_font_character_class_t {
    const hershey_font_character_class_enum_t character_class;
    const char *keyword;
    const char *desc;
} hershey_font_character_class_t;

typedef struct hershey_font_size_t {
    const hershey_font_size_enum_t size;
    const char *keyword;
    const char *desc;
} hershey_font_size_t;

typedef struct hershey_subclass_specifier_t {
    hershey_font_character_class_enum_t character_class;
    hershey_font_style_enum_t style;
    hershey_font_stroke_enum_t stroke;
    hershey_font_taper_enum_t taper;
    hershey_font_size_enum_t size;
} hershey_subclass_specifier_t;

typedef struct hershey_subclass_map_t {
    uint16_t from;
    uint16_t to;
    uint16_t nentries;
    hershey_subclass_specifier_t spec;
    char *desc;
} hershey_subclass_map_t;

typedef struct hershey_unicode_map_t {
    uint16_t i;
    uint16_t u16;
    uint16_t u8;
} hershey_unicode_map_t;

typedef struct unicode_hershey_map_t {
    char c;
    uint16_t gi;
} unicode_hershey_map_t;

typedef struct hershey_index_t {
    uint16_t index;
    const char *desc;
} hershey_index_t;

typedef struct futer_font_hershey_glyph_t futer_font_hershey_glyph_t;

typedef struct futer_fontdata_hershey_glyph_t {
    futer_font_hershey_glyph_t *glyph;
    uint8_t nverts; /* 5-7 */
    uint8_t averts;
    futer_point **verts;
    uint8_t nsegs;
    uint8_t *seglens;
} futer_fontdata_hershey_glyph_t;

typedef struct futer_font_glyph_meta_t {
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
} futer_font_glyph_meta_t;

typedef struct futer_font_hershey_glyph_t {
    uint16_t index; /* columns 0-4 */
    /* extents */
    int8_t left;  /* 8 */
    int8_t right; /* 9 */
    int8_t up;
    int8_t down;
    int8_t extent_width;
    int8_t extent_height;
    futer_font_glyph_meta_t *meta;
} futer_font_hershey_glyph_t;

extern futer_font_hershey_glyph_t *futer_font_hershey_space,
    *futer_font_hershey_end_of_string, *futer_font_hershey_newline,
    *futer_font_hershey_unmapped;

typedef struct futer_fontdata_hershey_t {
    char *filename;
    futer_font_hershey_glyph_t **glyphs;
    uint16_t nglyphs;
} futer_fontdata_hershey_t;

typedef struct futer_font_hershey_subclass_t {
    const hershey_subclass_specifier_t *spec;
    futer_font_hershey_glyph_t **glyphs;

    size_t nglyphs;
} futer_font_hershey_subclass_t;

typedef struct futer_font_hershey_t {
    futer_font_hershey_subclass_t *uc;
    futer_font_hershey_subclass_t *lc;
    futer_font_hershey_subclass_t *numerals;
    futer_font_hershey_subclass_t *rest;
    char *name;
    int8_t em;
    int8_t lineheight;
} futer_font_hershey_t;
