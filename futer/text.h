#pragma once

#include "futypes.h"

/**
 * a text block defines font size, margins and the like.
 *
 * there are pointers to locations where text attributes change. by
 * default all blocks start with no attributes set.
 *
 */


typedef enum futer_text_coordinate_attrs {
    FUTER_TEXT_COORD_ORIGIN_XY_TOP_LEFT,
    FUTER_TEXT_COORD_ORIGIN_Y_1ST_LINE_BASELINE,
    FUTER_TEXT_COORD_ORIGIN_CENTER,
} futer_text_coordinate_attrs_enum;

typedef enum futer_text_attrs {
    FUTER_TEXT_NONE,
    FUTER_TEXT_BOLD       = 1,
    FUTER_TEXT_ITALIC     = (1 << 1),
    FUTER_TEXT_UNDERLINE  = (1 << 2),
    FUTER_TEXT_STRIKETHRU = (1 << 3),
    FUTER_TEXT_INVERSE    = (1 << 4),
    FUTER_TEXT_BLINK      = (1 << 5),
    FUTER_TEXT_EMPHASIS   = (1 << 6),
} futer_text_attrs_enum;

typedef enum futer_text_block_style {
    FUTER_TEXT_STYLE_NONE,
    FUTER_TEXT_STYLE_PARAGRAPH,
    FUTER_TEXT_STYLE_HEADING,
    FUTER_TEXT_STYLE_QUOTE,
    FUTER_TEXT_STYLE_BLOCKQUOTE,
    FUTER_TEXT_STYLE_FIXED_WIDTH,
    FUTER_TEXT_STYLE_LIST_ORDERED,
    FUTER_TEXT_STYLE_LIST_UNORDERED,
} futer_text_block_style_enum;

typedef struct futer_text_attr {
    futer_text_attrs_enum attrs;
    uint32_t index;
} futer_text_attr_t;

typedef struct futer_text_block_attr {
    uint8_t size; /* in em-16th's, 0x40 being the norm */
    futer_text_attr_t **attrs;
    uint32_t nattrs;
    uint32_t aattrs;
    futer_text_block_style_enum style;
} futer_text_block_attr_t;

typedef struct futer_text_block {
    futer_string *content;
    futer_text_block_style_enum style;
} futer_text_block_t;

typedef struct futer_text_block_collection_item {
    TAILQ_ENTRY(futer_text_block_collection_item) items;
} futer_text_block_collection_item_t;

typedef struct futer_text_block_collection {
    TAILQ_HEAD(ftbc_tailhead, futer_text_block_collection_item);
    struct ftbc_tailhead *headp;

} futer_text_block_collection_t;
