#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"

futer_color_scheme_t *futer_create_default_color_scheme(void) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(schemep->entries, FUTER_NCOLPURPS,
                     sizeof(futer_palette_entry_t *));
    schemep->aentries = FUTER_NCOLPURPS;

    schemep->entries[FUTER_COLPURP_BG] =
        &futer->screen->palette->entries[17];

    schemep->entries[FUTER_COLPURP_FG] =
        &futer->screen->palette->entries[45];

    schemep->entries[FUTER_COLPURP_EMPHASIS] =
        &futer->screen->palette->entries[15];

    schemep->entries[FUTER_COLPURP_TEXTBG] =
        &futer->screen->palette->entries[FUTER_WHITE];

    schemep->entries[FUTER_COLPURP_TEXTFG] =
        &futer->screen->palette->entries[FUTER_BLACK];

    schemep->entries[FUTER_COLPURP_TOPLEFT] =
        &futer->screen->palette->entries[248];

    schemep->entries[FUTER_COLPURP_BOTTOMRIGHT] =
        &futer->screen->palette->entries[238];

    schemep->entries[FUTER_COLPURP_SUCCESS] =
        &futer->screen->palette->entries[FUTER_GREEN];

    schemep->entries[FUTER_COLPURP_FAILURE] =
        &futer->screen->palette->entries[FUTER_RED];

    return schemep;
}

futer_color_scheme_t *futer_get_default_color_scheme(void) {
    if (!futer->color_scheme)
        futer->color_scheme = futer_create_default_color_scheme();

    return futer->color_scheme;
}

futer_colormap_t *futer_create_default_colormap(void) {
    futer_colormap_t *colormapp;

    calloc_and_check(colormapp, 1, sizeof(futer_colormap_t));

    colormapp->bg  = 17;
    colormapp->fg  = 45;

    colormapp->ooh = 238;
    colormapp->wow = 248;

    colormapp->yay = FUTER_GREEN;
    colormapp->nay = FUTER_RED;

    return colormapp;
}

futer_colormap_t *futer_get_default_colormap(void) {
    if (!futer->prog->colormap)
        futer->prog->colormap = futer_create_default_colormap();

    return futer->prog->colormap;
}

void futer_print_style(futer_style *stylep) {
    eprintf(" -- style futid        %d\n", stylep->futid);
    eprintf(" -- font               %s\n", stylep->font->name);
    eprintf(" -- font em            %d px\n", stylep->font->em);
    eprintf(" -- font line height   %d px\n", stylep->font->lineheight);
    eprintf(" -- border width       %d px\n", stylep->border_width);
    eprintf(" -- margin             %d px\n", stylep->margin);
    eprintf(" -- padding            %d px\n", stylep->padding);
}

futer_style *futer_get_default_style(void) {
    if (!futer->prog->style) {
        futer_style *fstylep;

        calloc_and_check(fstylep, 1, sizeof(futer_style));

        ONE_OF_FUTYPE(fstylep, FUTYPE_STYLE);

        fstylep->button_border_width =
            FUTER_DEFAULT_STYLE_BUTTON_BORDER_WIDTH;
        fstylep->border_width = FUTER_DEFAULT_STYLE_BORDER_WIDTH;
        fstylep->margin       = FUTER_DEFAULT_STYLE_MARGIN;
        fstylep->padding      = FUTER_DEFAULT_STYLE_PADDING;

        fstylep->colormap     = futer_get_default_colormap();

        fstylep->color_scheme = futer_get_default_color_scheme();

        if (!fstylep->colormap)
            NOPE("colormap NULL");

        fstylep->font = futer_font_get_by_name("Principal");

        if (!fstylep->font)
            NOPE("font NULL");

        futer_style_calculate_em16ths(fstylep, FUTER_BASE_SCALE);

        futer->prog->style = fstylep;

        futer_print_style(fstylep);
    }

    return futer->prog->style;
}

futer_label *futer_get_default_label(void) {
    static futer_label *default_label;

    if (!default_label) {
        calloc_and_check(default_label, 1, sizeof(futer_label));

        ONE_OF_FUTYPE(default_label, FUTYPE_LABEL);
        default_label->text = futer_string_new("lorem ipsum");
    }

    return default_label;
}
