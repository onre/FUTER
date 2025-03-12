#pragma once

#include "futer.h"
#include "futypes.h"
#include "hershey.h"

void futer_font_hershey_calc_polylines(
    futer_fontdata_hershey_glyph_t *glyfp);
void futer_font_hershey_init(char *fontfile);
void futer_font_hershey_glyph_print_info_by_index(uint16_t index);
void futer_font_hershey_glyph_print_info(
    futer_font_hershey_glyph_t *glyfp);
futer_polyline **
futer_font_hershey_glyph_get_paths_by_index(uint16_t index);
futer_font_hershey_glyph_t *
futer_font_hershey_glyph_get_by_index(uint16_t index);
futer_font_hershey_glyph_t *
futer_font_hershey_glyph_get_by_glyph_index(uint16_t index);
futer_font_hershey_t *futer_font_hershey_get(void);
futer_font_hershey_t *futer_font_get_by_index(uint16_t n);
futer_font_hershey_t *futer_font_get_by_name(const char *name);
futer_font_hershey_subclass_t *futer_font_hershey_get_class_by_spec(
    const hershey_subclass_specifier_t *spec);
futer_font_hershey_subclass_t **futer_font_hershey_get_classes_by_spec(
    const hershey_subclass_specifier_t *spec);

futer_choices_t *futer_font_get_choices(void);

uint16_t futer_font_get_index_max(void);

/**
 * render_text.c rendering api
 */
futer_extents *futer_extents_new(void);
futer_extents *futer_render_text_get_real_extents(
    futer_string *text, futer_font_hershey_t *font, uint16_t scale);
futer_primitives *futer_render_text(futer_string *text,
                                    futer_font_hershey_t *font,
                                    xcb_gcontext_t *pen, uint16_t scale,
                                    int16_t x, int16_t y);
futer_primitives *futer_render_text2(futer_string *text,
                                     futer_font_hershey_t *font,
                                     xcb_gcontext_t *pen,
                                     uint16_t scale, int16_t x,
                                     int16_t y);

futer_font_hershey_glyph_t **
futer_render_text_utf8_to_glyphpp(futer_string *text,
                                  futer_font_hershey_t *font);

extern const unicode_hershey_map_t hershey_special_map[];
