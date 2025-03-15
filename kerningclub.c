#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#include "kerningclub.h"

#undef DISABLE_MOST_BUTTONS

/**
 * first, let's define a bunch of functions.
 *
 * this is the binding callback function for updating the info
 * textbox. see the map_cb() function for how it is set up.
 */
void info_cb(void *p, futer_binding_t *bip) {
    futer_drawable_simpletext_t *simpletextp;
    /**
     * kerningclub_state_t is the program state object's type. 
     */
    kerningclub_state_t *s;
    futer_string_t *str;

    if (bip->now) {
        /**
	 * FUCHEK will refuse to continue if it can't identify the
	 * object, so this is more of a sanity check than anything
	 * else.
	 */
        FUCHECK(p, FUTYPE_SIMPLETEXT);
        simpletextp = (futer_drawable_simpletext_t *) p;

        s           = (kerningclub_state_t *) futer->prog->state;

        /**
	 * manual memory allocation handling leads to solutions like
	 * this one. the internal string representation has some
	 * safeguards, is immutable and has string and its length
	 * permanently coupled. or at least as long as no-one writes
	 * outside their malloc()s.
	 */

        str         = futer_string_new_asprintf(
            "Zoom %d\nLine weight %d\n",
            s->glyphgrid->zoom,
            s->line_width
        );
        s->info->set_string(s->info, str);
        futer_string_destroy(str);
    }
}

/**
 * another one, updating the font name.
 */
void font_name_cb(void *p, futer_binding_t *bip) {
    futer_drawable_simpletext_t *simpletextp;
    kerningclub_state_t *s;
    futer_string_t *str;

    if (bip->now) {
        FUCHECK(p, FUTYPE_SIMPLETEXT);
        simpletextp = (futer_drawable_simpletext_t *) p;

        s           = (kerningclub_state_t *) futer->prog->state;

        str         = futer_string_new(s->font->name);
        s->font_name->set_string(s->font_name, str);
        futer_string_destroy(str);

        s->font_name->d.provoke(s->font_name);
    }
}

/**
 * this is the generic update request function called by the callbacks
 * if they want to have the grid and canvas redrawn.
 */
void update(kerningclub_state_t *s) { ; }

/**
 * line width button callbacks, grabbing the program state object
 * through the only global symbol of the library.
 */
void linewidthminus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->line_width > 0) {
        s->line_width--;
        render_cb(p, fep);
    }
}

void linewidthplus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->line_width < FUTER_LINE_WEIGHTS - 1) {
        s->line_width++;
        render_cb(p, fep);
    }
}

/**
 * these go through the different fonts. no dropdown component yet, so
 * buttons it is.
 */
void next_font_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->font_index == futer_font_get_index_max() - 1)
        s->font_index = 0;
    else s->font_index++;

    s->font = futer_font_get_by_index(s->font_index);
    render_cb(p, fep);
}

void previous_font_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->font_index == 0)
        s->font_index = futer_font_get_index_max() - 1;
    else s->font_index--;

    s->font = futer_font_get_by_index(s->font_index);
    render_cb(p, fep);
}

void render_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    futer_string_t *str;
    futer_extents *extents;

    s->lorem->font = s->font;
    s->lorem->state->draw |= FUTER_S_MUST_REDRAW;
    s->lorem->d.provoke(s->lorem);
}

/**
 * renders the alphabet and numbers.
 */
void old_render_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    futer_string_t *str;
    futer_extents *extents;

    futer_drawable_grid_clear(s->glyphgrid);

#if 0
    str = futer_string_new(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ\nabcdefghijklmnopqrstuvwxyz\n1234567890\n\nThe quick brown fox jumps\n over the lazy dog.\n\nAll work and no play\nmakes Jack a dull boy.\n\nLorem ipsum dolor sit amet,\nconsectetur adipisci elit,\nsed eiusmod tempor incidunt ut\nlabore et dolore magna aliqua."
    );

    extents =
        futer_render_text_get_real_extents(str, s->font, s->scale);

    /**
     * the draw_on_grid() function of the futer_drawable_grid drawable draws
     * things on the virtual coordinate system, so that the results
     * can be inspected with the grid providing scale reference.
     *
     * futer_gimme_pen() gives out free pens - these are graphical
     * contexts that hold colour and line width information. they
     * might be expanded to include line ending and joining rules as
     * well. here we're asking for the "emphasis" colour with the
     * default style of the program. line weight comes from a variable
     * in the program global state object and can be adjusted by
     * buttons.
     */
    futer_drawable_grid_draw_on_grid(
        s->glyphgrid,
        futer_render_text(
            str,
            s->font,
            &futer_gimme_pen(
                FUTER_COLPURP_EMPHASIS, NULL
            )[s->line_width],
            FUTER_BASE_SCALE,
            0 - extents->width / 2,
            0 - extents->height / 2
        )
    );
    futer_string_destroy(str);
    free(extents);
#endif
    s->lorem->state->draw |= FUTER_S_MUST_REDRAW;
    s->lorem->d.provoke(s->lorem);
}

/**
 * callbacks for the magnification adjustment buttons. nothing special here.
 */
void magnify_minus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    s->glyphgrid->zoom_minus(s->glyphgrid);
}

void magnify_plus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    s->glyphgrid->zoom_plus(s->glyphgrid);
}

void magnify_zero_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    s->glyphgrid->zoom_initial(s->glyphgrid);
}

void scale_minus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    if (s->scale > 0xf) s->scale -= 0x8;
}

void scale_plus_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    if (s->scale < 0xf0) s->scale += 0x8;
}

/**
 * this one, well, yes, it quits the program.
 */
void quit_cb(void *p, futer_event_t *fep) { futer_quit(0); }

/**
 * this one is passed as the callback function for the window and will
 * be ran once the window is mapped, which is the X11 term for
 * displaying. it sets up the data binding because at this point it's
 * certain that all the drawables have their geometries calculated and
 * their callbacks will result in data being displayed. before the
 * mapping has happened, the requests would just be silently ignored.
 */
void map_cb(void *p, futer_event_t *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;


    /**
     * here we set up bindings for watching the grid zoom variable in
     * the drawable instance object and the line weight variable in
     * the program state object.
     *
     * the params are the target drawable this binding will update,
     * the memory location to watch (address and width), callback
     * function and a void * to any arbitrary data we want to send. we
     * send a NULL as we don't have anything to send.
     */

    futer_binding_add(s->info, &s->glyphgrid->zoom, 1, info_cb, NULL);
    futer_binding_add(s->info, &s->line_width, 1, info_cb, NULL);
    /**
     * another one for the font name.
     */
    futer_binding_add(s->font_name, &s->font, 8, font_name_cb, NULL);
    /**
     * there's a separate timer interrupt-driven thread which updates
     * the bindings. at program start it runs at 60 Hz, adjusting the
     * frequency if necessary by monitoring the amount of cpu time it
     * has used and comparing this to elapsed wall-clock time.
     *
     * it does not seem to use any noticeable amount of resources, thus
     * the adjustment functionality has not been tested outside a 
     * synthetic context.
     */
    s->font       = futer_font_get_by_name("Principal");
    s->font_index = 0;

#if 0
    futer_binding_add(s->info, &futer->pointer_x, 2, info_cb, NULL);
    futer_binding_add(s->info, &futer->pointer_y, 2, info_cb, NULL);
#endif
}

/**
 * the classic.
 */
int main(int argc, char **argv) {
    uint16_t buttonheight, buttonwidth, buttonoffset;
    /**
     * this is the state object that gets passed around. it's also
     * reachable as futer->prog->state if needed.
     */
    kerningclub_state_t *s;
    futer_window_t *mainwin;

    futer_init("The Kerning Club afternoon session");

    /**
     * create a window with 2:1 aspect ratio and medium size (scale 0-0xf)
     */
    mainwin = futer_window_create_proportional(5, 3, 8);
    futer_window_set_title(
        mainwin, futer_string_new("The Kerning Club afternoon session")
    );
    calloc_and_check(s, 1, sizeof(kerningclub_state_t));

    futer->prog->state = s;

    s->scale           = FUTER_BASE_SCALE;

    /**
     * the EMS macro uses the em[1] value of the default font of the
     * default style at the default scale for setting
     * proportions. first argument is the integer part, second
     * argument is the amount of 1/16th's to add.
     *
     * futer_fraction does what one might guess, here we're using 1/8th's
     * of the main window width.
     *
     * [1] typographical unit meaning the width of capital M
     */
    buttonheight       = EMS(2, 0);
    buttonwidth        = futer_fraction(1, 6, 16, mainwin->size->width);
    buttonoffset       = EMS(0, 2);

    /**
     * so let's create a quit button first.
     */

    s->quit            = futer_button_create(NULL);
    s->quit->d.set_size(
        s->quit, futer_size_new(buttonwidth, buttonheight)
    );
    /**
     * TODO: position should not be mandatory as placement can be done without
     */
    s->quit->d.set_position(s->quit, futer_position_new(0, 0));

    /**
     * the first argument sets the placement mode. next two would set
     * coordinate system origins if coordinate-based placement were
     * used. last two set the button to gravitate towards the bottom
     * left.
     */
    s->quit->d.set_placement(
        s->quit,
        futer_placement_new(
            FUTER_PLACEMENT_GRAVITATIONAL,
            0,
            0,
            FUTER_POS_H_RIGHT,
            FUTER_POS_V_BOTTOM
        )
    );
    /**
     * add a callback.
     */
    s->quit->d.click = quit_cb;

    futer_button_set_label(s->quit, futer_string_new("Quit"));
    mainwin->s.add_sub(mainwin, s->quit);
#ifndef DISABLE_MOST_BUTTONS
    /**
     * "Magnify -" button
     */

    s->magnify_minus = futer_button_create(NULL);
    s->magnify_minus->d.set_size(
        s->magnify_minus, futer_size_new(buttonwidth, buttonheight)
    );

    s->magnify_minus->d.set_position(
        s->magnify_minus, futer_position_new(buttonoffset, EMS(0, 0))
    );
    s->magnify_minus->d.set_placement(
        s->magnify_minus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->magnify_minus->d.click = magnify_minus_cb;

    futer_button_set_label(
        s->magnify_minus, futer_string_new("Magnify -")
    );
    mainwin->s.add_sub(mainwin, s->magnify_minus);

    /**
     * "Magnify 0" button
     */

    s->magnify_zero = futer_button_create(NULL);
    s->magnify_zero->d.set_size(
        s->magnify_zero, futer_size_new(buttonwidth, buttonheight)
    );

    s->magnify_zero->d.set_position(
        s->magnify_zero,
        futer_position_new(buttonoffset, buttonheight + EMS(0, 2))
    );

    s->magnify_zero->d.set_placement(
        s->magnify_zero,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->magnify_zero->d.click = magnify_zero_cb;

    futer_button_set_label(
        s->magnify_zero, futer_string_new("Magnify 0")
    );
    mainwin->s.add_sub(mainwin, s->magnify_zero);
    /**
     * "Magnify +" button
     */

    s->magnify_plus = futer_button_create(NULL);
    s->magnify_plus->d.set_size(
        s->magnify_plus, futer_size_new(buttonwidth, buttonheight)
    );

    s->magnify_plus->d.set_position(
        s->magnify_plus,
        futer_position_new(buttonoffset, buttonheight + EMS(2, 4))
    );

    s->magnify_plus->d.set_placement(
        s->magnify_plus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->magnify_plus->d.click = magnify_plus_cb;

    futer_button_set_label(
        s->magnify_plus, futer_string_new("Magnify +")
    );
    mainwin->s.add_sub(mainwin, s->magnify_plus);

    /**
     * "Render" button
     */

    s->render = futer_button_create(NULL);
    s->render->d.set_size(
        s->render, futer_size_new(buttonwidth, buttonheight)
    );
    s->render->d.set_position(
        s->render,
        futer_position_new(buttonoffset, buttonheight * 2 + EMS(2, 6))
    );

    s->render->d.set_placement(
        s->render,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_BOTTOM
        )
    );
    s->render->d.click = render_cb;

    futer_button_set_label(s->render, futer_string_new("Render"));
    mainwin->s.add_sub(mainwin, s->render);

    /**
     * "Line width +" button
     */

    s->line_width_plus = futer_button_create(NULL);
    s->line_width_plus->d.set_size(
        s->line_width_plus, futer_size_new(buttonwidth, buttonheight)
    );

    s->line_width_plus->d.set_position(
        s->line_width_plus,
        futer_position_new(buttonoffset, buttonheight * 3 + EMS(2, 8))
    );

    s->line_width_plus->d.set_placement(
        s->line_width_plus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->line_width_plus->d.click = linewidthplus_cb;

    futer_button_set_label(
        s->line_width_plus, futer_string_new("Line width +")
    );
    mainwin->s.add_sub(mainwin, s->line_width_plus);

    /**
     * "Line width -" button
     */

    s->line_width_minus = futer_button_create(NULL);
    s->line_width_minus->d.set_size(
        s->line_width_minus, futer_size_new(buttonwidth, buttonheight)
    );

    s->line_width_minus->d.set_position(
        s->line_width_minus,
        futer_position_new(buttonoffset, buttonheight * 4 + EMS(2, 10))
    );

    s->line_width_minus->d.set_placement(
        s->line_width_minus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->line_width_minus->d.click = linewidthminus_cb;

    futer_button_set_label(
        s->line_width_minus, futer_string_new("Line width -")
    );
    mainwin->s.add_sub(mainwin, s->line_width_minus);
    /**
     * "Line width +" button
     */

    s->scale_plus = futer_button_create(NULL);
    s->scale_plus->d.set_size(
        s->scale_plus, futer_size_new(buttonwidth, buttonheight)
    );

    s->scale_plus->d.set_position(
        s->scale_plus,
        futer_position_new(buttonoffset, buttonheight * 5 + EMS(2, 12))
    );

    s->scale_plus->d.set_placement(
        s->scale_plus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->scale_plus->d.click = scale_plus_cb;

    futer_button_set_label(s->scale_plus, futer_string_new("Scale +"));
    mainwin->s.add_sub(mainwin, s->scale_plus);

    /**
     * "Line width -" button
     */

    s->scale_minus = futer_button_create(NULL);
    s->scale_minus->d.set_size(
        s->scale_minus, futer_size_new(buttonwidth, buttonheight)
    );

    s->scale_minus->d.set_position(
        s->scale_minus,
        futer_position_new(buttonoffset, buttonheight * 6 + EMS(2, 14))
    );

    s->scale_minus->d.set_placement(
        s->scale_minus,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->scale_minus->d.click = scale_minus_cb;

    futer_button_set_label(s->scale_minus, futer_string_new("Scale -"));
    mainwin->s.add_sub(mainwin, s->scale_minus);

    /**
     * "Next font" button
     */

    s->next_font = futer_button_create(NULL);
    s->next_font->d.set_size(
        s->next_font, futer_size_new(buttonwidth, buttonheight)
    );

    s->next_font->d.set_position(
        s->next_font,
        futer_position_new(buttonoffset, buttonheight * 7 + EMS(3, 0))
    );

    s->next_font->d.set_placement(
        s->next_font,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->next_font->d.click = next_font_cb;

    futer_button_set_label(s->next_font, futer_string_new("Next font"));
    mainwin->s.add_sub(mainwin, s->next_font);

    /**
     * "Previous font" button
     */

    s->previous_font = futer_button_create(NULL);
    s->previous_font->d.set_size(
        s->previous_font, futer_size_new(buttonwidth, buttonheight)
    );

    s->previous_font->d.set_position(
        s->previous_font,
        futer_position_new(buttonoffset, buttonheight * 8 + EMS(3, 2))
    );

    s->previous_font->d.set_placement(
        s->previous_font,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );
    s->previous_font->d.click = previous_font_cb;

    futer_button_set_label(
        s->previous_font, futer_string_new("Previous font")
    );
    mainwin->s.add_sub(mainwin, s->previous_font);
#endif
    /**
     * the glyph canvas component, whose existence is not even a bit questionable
     */

    s->glyphcanvas = futer_canvas_create(
        futer_size_new(
            futer_fraction(5, 6, 16, mainwin->size->width) - EMS(1, 0),
            mainwin->size->height - EMS(6, 0)
        ),
        futer_position_new(
            futer_fraction(1, 6, 16, mainwin->size->width) + EMS(1, 0),
            EMS(2, 0)
        )
    );

    s->glyphcanvas->set_canvas_size(
        s->glyphcanvas, futer_size_new(GRID_WIDTH, GRID_HEIGHT)
    );

    s->glyphcanvas->d.set_placement(
        s->glyphcanvas,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            0,
            0,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );

#if 0
    s->glyphcanvas->d.set_style(s->glyphcanvas, futer_style_new(NULL));
    s->glyphcanvas->style->color_scheme =
        futer_color_scheme_copy(futer_create_default_color_scheme());
    s->glyphcanvas->style->color_scheme->entries[FUTER_COLPURP_BG] =
        &futer->screen->palette->entries[FUTER_BLACK];
#endif

    /**
     * the grid component, which provides a virtual coordinate system on which
     * all drawing operations can be done, just like on any other drawable.
     */

    s->glyphgrid = futer_drawable_grid_create(
        GRID_WIDTH,
        GRID_HEIGHT,
        GRID_H_LINES,
        GRID_V_LINES,
        GRID_SUBDIV,
        INITIAL_ZOOM,
        FUTER_DRAWABLE_GRIDOPT_NONE
    );
    s->glyphgrid->d.set_size(s->glyphgrid, s->glyphcanvas->canvas_size);
    s->glyphgrid->d.set_position(s->glyphgrid, futer->zero_position);
    s->glyphgrid->d.set_placement(
        s->glyphgrid, futer->default_placement
    );
#if 0
    s->glyphgrid->gridpen = &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->subdivpen =
        &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->highlightpen =
        &futer->screen->palette->entries[242].gc[1];
#endif
    /**
     * grid is added as a child of the canvas. the idea would be for
     * the grid to be able to render itself full-size on the canvas,
     * which would then copy the area to the display server. however,
     * this requires more backend code to be written.
     *
     * ...it is all written now...
     */

    /* s->glyphcanvas->s.add_sub(s->glyphcanvas, s->glyphgrid); */

    mainwin->s.add_sub(mainwin, s->glyphcanvas);

    s->lorem = futer_drawable_simpletext_create(FUTER_IPSUM, 1, NULL);
    s->lorem->d.set_size(
        s->lorem, futer_size_new(GRID_WIDTH, GRID_HEIGHT)
    );
    s->lorem->d.set_position(s->lorem, futer->zero_position);
    s->lorem->traits |= FUTER_TRAIT_WANT_FRAME;
    s->lorem->scale = 0xfd;
    s->lorem->d.set_placement(
        s->lorem,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );

    s->glyphcanvas->s.add_sub(s->glyphcanvas, s->lorem);



    /**
     * a simple text drawable with empty contents, placed with
     * absolute coordinates with origin set to the bottom left corner.
     */
    s->info = futer_drawable_simpletext_create(
        "toimimisen nykytila", 0, NULL
    );
    s->info->d.set_size(
        s->info, futer_size_new(buttonwidth, buttonheight * 4)
    );
    s->info->d.set_position(
        s->info,
        futer_position_new(buttonoffset, buttonheight * -4 - EMS(2, 0))
    );
    s->info->scale = FUTER_BASE_SCALE / 2;
    s->info->d.set_placement(
        s->info,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_BOTTOM,
            FUTER_POS_H_ABS,
            FUTER_POS_V_ABS
        )
    );

    /**
     * add the trait for it so that it gets a frame and looks nicer.
     */
    s->info->traits = FUTER_TRAIT_WANT_FRAME;

    mainwin->s.add_sub(mainwin, s->info);


    /**
     * display the font name on top center in appropriately large type.
     */
    s->font_name =
        futer_drawable_simpletext_create("placeholder", 0, NULL);
    s->font_name->d.set_size(
        s->font_name, futer_size_new(buttonwidth * 3, EMS(1, 4))
    );
    s->font_name->d.set_position(
        s->font_name,
        futer_position_new(buttonwidth + EMS(1, 0), EMS(0, 7))
    );
    s->font_name->d.set_placement(
        s->font_name,
        futer_placement_new(
            FUTER_PLACEMENT_ABSOLUTE,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_CENTER,
            FUTER_POS_V_TOP
        )
    );

    mainwin->s.add_sub(mainwin, s->font_name);


    /**
     * finally, let's set the map callback and...
     */
    mainwin->first_map_callback = map_cb;

    /**
     * ...Поехали!
     */
    futer_window_map(mainwin);
    futer_is_now();

    return 0;
}
