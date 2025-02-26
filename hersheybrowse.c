#include "flucky-luke.h"
#include "futer/futer.h"
#include "futer/lut.h"

static futer_window *mainwin;
static futer_style *glyphstyle;
static futer_text *glyph;
static uint16_t glyphfontindex;


void quit(futer_generic *p, futer_event *e) { futer_quit(0); }

void next_font(futer_generic *p, futer_event *e) {
    if (glyphfontindex == 19)
	glyphfontindex = 0;
    else
	glyphfontindex++;

    glyphstyle->font = futer_font_hershey_superclass_get_by_index(glyphfontindex);

    printf("Font: %s\n", glyphstyle->font->name);
    
    futer_drawable_request_refresh((futer_drawable *) glyph);
}

void previous_font(futer_generic *p, futer_event *e) {
    if (glyphfontindex == 0)
	glyphfontindex = 19;
    else
	glyphfontindex--;

    glyphstyle->font = futer_font_hershey_superclass_get_by_index(glyphfontindex);

    printf("Font: %s\n", glyphstyle->font->name);
    
    futer_drawable_request_refresh((futer_drawable *) glyph);
}

int main(int argc, char **argv) {
    futer_button *quit_button, *next_button, *prev_button;
    futer_window_config *conf;

    conf = calloc(1, sizeof(futer_window_config));
    if (!conf)
        NOPE("calloc");

    conf->position.x  = 0;
    conf->position.y  = 0;

    conf->size.width  = 800;
    conf->size.height = 700;

    futer_init();
    mainwin = futer_window_create(conf);

    quit_button = futer_button_create(NULL);

    futer_button_set_label(quit_button, futer_string_new("Quit"));
    futer_button_set_size(quit_button, futer_size_new(200, 64));
    futer_button_set_position(
        quit_button,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_RIGHT,
                           FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable *) quit_button);

    quit_button->click = quit;

    prev_button = futer_button_create(NULL);

    futer_button_set_label(prev_button, futer_string_new("Previous"));
    futer_button_set_size(prev_button, futer_size_new(200, 64));
    futer_button_set_position(
        prev_button,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable *) prev_button);

    next_button = futer_button_create(NULL);

    futer_button_set_label(next_button, futer_string_new("Next"));
    futer_button_set_size(next_button, futer_size_new(200, 64));
    futer_button_set_position(
        next_button,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_CENTER,
                           FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable *) next_button);

    next_button->click = next_font;
    prev_button->click = previous_font;
    
    glyph = futer_text_create("ABCD efgh 1234");
    glyphstyle = futer_style_new(NULL);
    futer_text_set_style(glyph, glyphstyle);
    glyph->scale = 0xff;

    futer_drawable_set_size((futer_drawable *) glyph, futer_size_new(500, 600));
    futer_drawable_set_position(
        (futer_drawable *) glyph,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_RIGHT,
                           FUTER_POS_V_TOP));

    futer_window_add_child(mainwin, (futer_drawable *) glyph);
    
    futer_window_map(mainwin);
    futer_window_set_title(
        mainwin, futer_string_new("Hershey font browser"));

    if (!mainwin->error)
        futer_yield();
    else
        eprintf("error :( mainwin: %d\n", mainwin->error);
}
