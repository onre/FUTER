#pragma once

#include "os.h"

/**
 * all the simple typedefs should go here.
 */

typedef uint8_t futer_bpp_t;
typedef uint8_t futer_line_width_t;
typedef uint8_t futer_smallindex_t;

typedef uint16_t futer_mediumindex_t;
typedef uint16_t futer_palette_index_t;
typedef uint16_t futer_scale_factor_t;
typedef uint16_t futer_tabindex_order_t;
typedef uint16_t futer_zoom_factor_t;

typedef int32_t futer_xy_t; /* x, y coord */
typedef int32_t futer_string_index_t;
typedef int32_t futer_string_word_index_t;

typedef uint32_t futer_wh_t; /* width, height */
typedef uint32_t futer_largeindex_t;
typedef uint32_t futer_rgb_t;
typedef uint32_t futid_t;

typedef uint64_t futer_micros;
typedef uint64_t futer_millis;
typedef uint64_t futer_nanos;
typedef uint64_t futer_seconds;

typedef xcb_gcontext_t futer_pen_t;
