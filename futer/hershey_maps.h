#pragma once

#include "hershey.h"

const static hershey_font_character_class_t
    hershey_font_character_class_map[] = {
        {HERSHEY_CCLASS_NONE, "--", "(none)"},
        {HERSHEY_CCLASS_LC, "LC", "lowercase"},
        {HERSHEY_CCLASS_UC, "UC", "uppercase"},
        {HERSHEY_CCLASS_NUMERAL, "NUMERALS", "numerals"},
        {HERSHEY_CCLASS_OTHER, "--", "other"},
};

const static hershey_font_style_t hershey_font_style_map[] = {
    {HERSHEY_STYLE_NONE, "--", "(none)"},
    {HERSHEY_STYLE_ROMAN, "ROMAN", "Roman"},
    {HERSHEY_STYLE_GREEK, "GREEK", "Greek"},
    {HERSHEY_STYLE_ITALIC, "ITALIC", "Italic"},
    {HERSHEY_STYLE_SCRIPT, "SCRIPT", "Script"},
    {HERSHEY_STYLE_CYRILLIC, "CYRILLIC", "Cyrillic"},
    {HERSHEY_STYLE_GERMAN, "GERMAN", "German"},
    {HERSHEY_STYLE_ENGLISH, "ENGLISH", "English"},
    {HERSHEY_STYLE_ITALIAN, "ITALIAN", "Italian"},
};

const static hershey_font_stroke_t hershey_font_stroke_map[] = {
    {HERSHEY_STROKE_NONE, "--", "(none)"},
    {HERSHEY_STROKE_UNIPLEX, "UNIPLEX", "Uniplex"},
    {HERSHEY_STROKE_DUPLEX, "DUPLEX", "Duplex"},
    {HERSHEY_STROKE_TRIPLEX, "TRIPLEX", "Triplex"},
};

const static hershey_font_taper_t hershey_font_taper_map[] = {
    {HERSHEY_TAPER_NONE, "--", "(none)"},
    {HERSHEY_TAPER_SIMPLEX, "SIMPLEX", "Simplex"},
    {HERSHEY_TAPER_COMPLEX, "COMPLEX", "Complex"},
    {HERSHEY_TAPER_GOTHIC, "GOTHIC", "Gothic"},
};

const static hershey_font_size_t hershey_font_size_map[] = {
    {HERSHEY_SIZE_NONE, "--", "(none)"},
    {HERSHEY_SIZE_PRINCIPAL, "PRIN", "Principal"},
    {HERSHEY_SIZE_INDEXICAL, "INDEX", "Indexical"},
    {HERSHEY_SIZE_CARTOGRAPHICAL, "CARTOGRAPHIC", "Cartographical"},
};

const static uint8_t hershey_font_style_count =
    sizeof(hershey_font_style_map) / sizeof(hershey_font_style_t);
const static uint8_t hershey_font_stroke_count =
    sizeof(hershey_font_stroke_map) / sizeof(hershey_font_stroke_t);
const static uint8_t hershey_font_taper_count =
    sizeof(hershey_font_taper_map) / sizeof(hershey_font_taper_t);
const static uint8_t hershey_font_size_count =
    sizeof(hershey_font_size_map) / sizeof(hershey_font_size_t);
const static uint8_t hershey_font_character_class_count =
    sizeof(hershey_font_character_class_map)
    / sizeof(hershey_font_character_class_t);
