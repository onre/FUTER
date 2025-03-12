#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"

futer_color_scheme_t *futer_get_default_color_scheme(void) {
    if (!futer->color_scheme)
        NOPE("no default color scheme, init should have created it ");

    return futer->color_scheme;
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

void futer_set_default_style(futer_style *stylep) {
    if (stylep) {
        FUCHECK(stylep, FUTYPE_STYLE);
    } else {

        calloc_and_check(stylep, 1, sizeof(futer_style));

        ONE_OF_FUTYPE(stylep, FUTYPE_STYLE);

        stylep->button_border_width =
            FUTER_DEFAULT_STYLE_BUTTON_BORDER_WIDTH;
        stylep->border_width = FUTER_DEFAULT_STYLE_BORDER_WIDTH;
        stylep->margin       = FUTER_DEFAULT_STYLE_MARGIN;
        stylep->padding      = FUTER_DEFAULT_STYLE_PADDING;

        stylep->color_scheme = futer_get_default_color_scheme();

        stylep->font         = futer_font_get_by_name("Principal");

        if (!stylep->font)
            NOPE("font NULL");

        futer_style_calculate_em16ths(stylep, FUTER_BASE_SCALE);

        futer->style = stylep;

        futer_print_style(stylep);
    }

    futer->style = stylep;
}

futer_style *futer_get_default_style(void) { return futer->style; }

futer_label *futer_get_default_label(void) {
    static futer_label *default_label;

    if (!default_label) {
        calloc_and_check(default_label, 1, sizeof(futer_label));

        ONE_OF_FUTYPE(default_label, FUTYPE_LABEL);
        default_label->text = futer_string_new("lorem ipsum");
    }

    return default_label;
}
