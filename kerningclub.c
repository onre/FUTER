#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

#include "kerningclub.h"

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
    futer_string *str;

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
        str = futer_string_new_asprintf("Zoom %d\nLine weight %d\n",
                                        s->glyphgrid->zoom,
                                        s->lineweight);
        s->info->set_string(s->info, str);
        futer_string_destroy(str);

        update(s);
    }
}

/**
 * this is the generic update request function called by the callbacks
 * if they want to have the grid and canvas redrawn.
 */
void update(kerningclub_state_t *s) {
    futer_drawable_request_refresh(s->glyphgrid);
}

/**
 * line width button callbacks, grabbing the program state object
 * through the only global symbol of the library.
 */
void linewidthminus_cb(void *p, futer_event *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->lineweight > 0) {
        s->lineweight--;
        render_cb(p, fep);
    }
}

void linewidthplus_cb(void *p, futer_event *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    if (s->lineweight < FUTER_LINE_WEIGHTS - 1) {
        s->lineweight++;
        render_cb(p, fep);
    }
}

/**
 * renders the alphabet and numbers.
 */
void render_cb(void *p, futer_event *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;
    futer_string *str;
    futer_extents *extents;

    futer_grid_clear(s->glyphgrid);

    str = futer_string_new(
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ\nabcdefghijklmnopqrstuvwxyz\n1234567890");

    extents = futer_render_text_get_real_extents(
        str, futer->prog->style->font, s->info->scale);

    /**
     * the draw_on_grid() function of the futer_grid drawable draws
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
    futer_grid_draw_on_grid(
        s->glyphgrid,
        futer_render_text(str, futer->prog->style->font,
                          &futer_gimme_pen(FUTER_COLPURP_EMPHASIS,
                                           NULL)[s->lineweight],
                          FUTER_BASE_SCALE, 0 - extents->width / 2,
                          0 - extents->height / 2));
    futer_string_destroy(str);
    free(extents);

    update(s);
}

/**
 * callbacks for the magnification adjustment buttons. nothing special here.
 */
void zoomin_cb(void *p, futer_event *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    s->glyphgrid->zoom += s->glyphgrid->zoom / 8;
    update(s);
}

void zoomout_cb(void *p, futer_event *fep) {
    kerningclub_state_t *s = (kerningclub_state_t *) futer->prog->state;

    s->glyphgrid->zoom -= s->glyphgrid->zoom / 8;
    update(s);
}

/**
 * this one, well, yes, it quits the program.
 */
void quit_cb(void *p, futer_event *fep) { futer_quit(0); }

/**
 * this one is passed as the callback function for the window and will
 * be ran once the window is mapped, which is the X11 term for
 * displaying. it sets up the data binding because at this point it's
 * certain that all the drawables have their geometries calculated and
 * their callbacks will result in data being displayed. before the
 * mapping has happened, the requests would just be silently ignored.
 */
void map_cb(void *p, futer_event *fep) {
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
    futer_binding_add(s->info, &s->lineweight, 1, info_cb, NULL);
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
    futer_window *mainwin;

    futer_init("The Kerning Club afternoon session");

    /**
     * create a window with 2:1 aspect ratio and medium size (scale 0-0xf)
     */
    mainwin = futer_window_create_proportional(2, 1, 8);
    futer_window_set_title(
        mainwin,
        futer_string_new("The Kerning Club afternoon session"));
    calloc_and_check(s, 1, sizeof(kerningclub_state_t));

    futer->prog->state = s;

    s->font            = futer->prog->style->font;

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
    buttonwidth        = futer_fraction(1, 8, mainwin->size->width);
    buttonoffset       = EMS(0, 2);

    /**
     * so let's create a quit button first.
     */

    s->quit            = futer_button_create(NULL);
    s->quit->set_size(s->quit,
                      futer_size_new(buttonwidth, buttonheight));
    /**
     * TODO: position should not be mandatory as placement can be done without
     */
    s->quit->set_position(s->quit, futer_position_new(0, 0));

    /**
     * the first argument sets the placement mode. next two would set
     * coordinate system origins if coordinate-based placement were
     * used. last two set the button to gravitate towards the bottom
     * left.
     */
    s->quit->set_placement(
        s->quit,
        futer_placement_new(FUTER_PLACEMENT_GRAVITATIONAL, 0, 0,
                            FUTER_POS_H_RIGHT, FUTER_POS_V_BOTTOM));
    /**
     * add a callback.
     */
    s->quit->click = quit_cb;

    futer_button_set_label(s->quit, futer_string_new("Quit"));
    futer_window_add_child(mainwin, s->quit);

    /**
     * "Magnify -" button
     */

    s->zoomin = futer_button_create(NULL);
    s->zoomin->set_size(s->zoomin,
                        futer_size_new(buttonwidth, buttonheight));

    s->zoomin->set_position(
        s->zoomin, futer_position_new(buttonoffset, EMS(2, 0)));
    s->zoomin->set_placement(
        s->zoomin,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->zoomin->click = zoomin_cb;

    futer_button_set_label(s->zoomin, futer_string_new("Magnify -"));
    futer_window_add_child(mainwin, s->zoomin);

    /**
     * "Magnify +" button
     */

    s->zoomout = futer_button_create(NULL);
    s->zoomout->set_size(s->zoomout,
                         futer_size_new(buttonwidth, buttonheight));

    s->zoomout->set_position(
        s->zoomout,
        futer_position_new(buttonoffset, buttonheight + EMS(2, 4)));

    s->zoomout->set_placement(
        s->zoomout,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->zoomout->click = zoomout_cb;

    futer_button_set_label(s->zoomout, futer_string_new("Magnify +"));
    futer_window_add_child(mainwin, s->zoomout);

    /**
     * "Render" button
     */

    s->render = futer_button_create(NULL);
    s->render->set_size(s->render,
                        futer_size_new(buttonwidth, buttonheight));
    s->render->set_position(
        s->render,
        futer_position_new(buttonoffset, buttonheight * 2 + EMS(2, 6)));

    s->render->set_placement(
        s->render,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_BOTTOM));
    s->render->click = render_cb;

    futer_button_set_label(s->render, futer_string_new("Render"));
    futer_window_add_child(mainwin, s->render);

    /**
     * "Line width +" button
     */

    s->linewidthplus = futer_button_create(NULL);
    s->linewidthplus->set_size(
        s->linewidthplus, futer_size_new(buttonwidth, buttonheight));

    s->linewidthplus->set_position(
        s->linewidthplus,
        futer_position_new(buttonoffset, buttonheight * 3 + EMS(2, 8)));

    s->linewidthplus->set_placement(
        s->linewidthplus,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->linewidthplus->click = linewidthplus_cb;

    futer_button_set_label(s->linewidthplus,
                           futer_string_new("Line width +"));
    futer_window_add_child(mainwin, s->linewidthplus);

    /**
     * "Line width -" button
     */

    s->linewidthminus = futer_button_create(NULL);
    s->linewidthminus->set_size(
        s->linewidthminus, futer_size_new(buttonwidth, buttonheight));

    s->linewidthminus->set_position(
        s->linewidthminus,
        futer_position_new(buttonoffset,
                           buttonheight * 4 + EMS(2, 10)));

    s->linewidthminus->set_placement(
        s->linewidthminus,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));
    s->linewidthminus->click = linewidthminus_cb;

    futer_button_set_label(s->linewidthminus,
                           futer_string_new("Line width -"));
    futer_window_add_child(mainwin, s->linewidthminus);

    /**
     * the glyph canvas component, whose existence is a bit questionable
     */

    s->glyphcanvas = futer_canvas_create(
        futer_size_new(futer_fraction(3, 4, mainwin->size->width),
                       mainwin->size->height - EMS(6, 0)),
        futer_position_new(futer_fraction(1, 8, mainwin->size->width)
                               + EMS(1, 0),
                           EMS(2, 0)));

    s->glyphcanvas->set_placement(
        s->glyphcanvas,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE, 0, 0,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));

    s->glyphcanvas->set_style(s->glyphcanvas, futer_style_new(NULL));
    s->glyphcanvas->style->color_scheme =
        futer_color_scheme_copy(futer_create_default_color_scheme());
    s->glyphcanvas->style->color_scheme->entries[FUTER_COLPURP_BG] =
        &futer->screen->palette->entries[FUTER_BLACK];

    /**
     * the grid component, which provides a virtual coordinate system on which
     * all drawing operations can be done, just like on any other drawable.
     */

    s->glyphgrid = futer_grid_create(1000, 300, 100, 30, 10, 100,
                                     FUTER_GRIDOPT_NONE);
    s->glyphgrid->set_size(s->glyphgrid, s->glyphcanvas->size);
    s->glyphgrid->set_position(s->glyphgrid, futer->zero_position);
    s->glyphgrid->set_placement(s->glyphgrid, futer->default_placement);

    s->glyphgrid->gridpen = &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->subdivpen =
        &futer->screen->palette->entries[238].gc[1];
    s->glyphgrid->highlightpen =
        &futer->screen->palette->entries[242].gc[1];

    /**
     * grid is added as a child of the canvas. the idea would be for
     * the grid to be able to render itself full-size on the canvas,
     * which would then copy the area to the display server. however,
     * this requires more backend code to be written.
     */
    futer_canvas_add_child(s->glyphcanvas, s->glyphgrid);
    futer_window_add_child(mainwin, s->glyphcanvas);

    /**
     * a simple text drawable with empty contents, placed with
     * absolute coordinates with origin set to the bottom left corner.
     */
    s->info = futer_drawable_simpletext_create(
        "", &futer_gimme_pen(FUTER_COLPURP_FG, NULL)[0], NULL);
    s->info->set_size(s->info,
                      futer_size_new(buttonwidth, buttonheight * 4));
    s->info->set_position(
        s->info, futer_position_new(buttonoffset,
                                    buttonheight * -4 - EMS(2, 0)));
    s->info->set_placement(
        s->info,
        futer_placement_new(FUTER_PLACEMENT_ABSOLUTE,
                            FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_BOTTOM,
                            FUTER_POS_H_ABS, FUTER_POS_V_ABS));

    /**
     * add the trait for it so that it gets a frame and looks nicer.
     */
    s->info->traits = FUTER_TRAIT_WANT_FRAME;

    futer_window_add_child(mainwin, s->info);

    /**
     * finally, let's set the map callback and...
     */
    mainwin->map_callback = map_cb;

    /**
     * ...Поехали!
     */
    futer_window_map(mainwin);
    futer_is_now();

    return 0;
}
