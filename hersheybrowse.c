#include "futer/futer.h"
#include "futer/fucros.h"
#include "futer/lut.h"
#include "futer/font.h"

static futer_window_t *mainwin;
#if 0
static futer_style *glyphstyle;
static futer_text *glyph, *glyphname, *eminfo, *exup, *exdn, *exl, *exr;
static uint16_t glyphfontindex;
#endif
static futer_drawstuff *drawstuffp;
static int16_t basegi;
static futer_drawable_grid_t *grid;
static futer_colorpicker *colorpicker;

#define X_SQUARES 16
#define Y_SQUARES 8

void quit(void *p, futer_event_t *e) { futer_quit(0); }

void glyphname_cb(futer_drawable_t *fdp, futer_binding_t *bip) {
    futer_font_hershey_t *fontp;
    futer_text *ftp;

    if (fdp->futype == FUTYPE_TEXT) ftp = (futer_text *) fdp;
    else return;

    if (bip->now) {
        futer_string_t *fsp;
        fontp = (futer_font_hershey_t *) bip->now;
        fsp   = futer_string_new(fontp->name);
        futer_text_set_string(ftp, fsp);
        futer_string_destroy(fsp);
    }
}

void em_cb(futer_drawable_t *fdp, futer_binding_t *bip) {
    futer_font_hershey_t *fontp;
    futer_string_t *fsp;
    futer_text *ftp;

    if (fdp->futype == FUTYPE_TEXT) ftp = (futer_text *) fdp;
    else return;

    fontp = (futer_font_hershey_t *) bip->now;
    fsp   = futer_string_new_asprintf("em %d px", fontp->em);
    futer_text_set_string(ftp, fsp);
    futer_string_destroy(fsp);
}

void extent_cb(futer_drawable_t *fdp, futer_binding_t *bip) {
    futer_string_t *fsp;
    futer_text *ftp;

    if (fdp->futype == FUTYPE_TEXT) ftp = (futer_text *) fdp;
    else return;

    fsp = futer_string_new_asprintf(
        "%s %d px", (char *) bip->data, (int16_t) bip->now
    );
    futer_text_set_string(ftp, fsp);
    futer_string_destroy(fsp);
}

#if 0
void change_font(void) {
    futer_string *name_fsp;

    dprintf(D_LOL "font index %d\n", glyphfontindex);

    futer_drawable_set_font((futer_drawable *) glyph,
                            futer_font_get_by_index(glyphfontindex));
    futer_drawable_request_refresh((futer_drawable *) glyph);
}


void next_font(futer_generic *p, futer_event *e) {
    if (glyphfontindex == futer_font_get_index_max() - 1)
        glyphfontindex = 0;
    else
        glyphfontindex++;
    change_font();
}

void previous_font(futer_generic *p, futer_event *e) {
    if (glyphfontindex == 0)
        glyphfontindex = futer_font_get_index_max() - 1;
    else
        glyphfontindex--;
    change_font();
}
#endif



void render_glyphs() {
    uint16_t /* xoff,*/ yoff, xstep, ystep, x, y;
    futer_polyfill_t *pfp;
    int paletteindex;
    return;

#define PROWS  12
#define PCOLS  18
#define PXSTEP 20
#define PYSTEP 20

    xstep        = PXSTEP;
    ystep        = PYSTEP;
    paletteindex = 0;

    for (int i = 0; i < 16; i++) {
        pfp = futer_polyfill_new(4);

        futer_polyfill_add_point(pfp, i * xstep, 0);
        futer_polyfill_add_point(pfp, i * xstep + xstep, 0);
        futer_polyfill_add_point(pfp, i * xstep + xstep, ystep);
        futer_polyfill_add_point(pfp, i * xstep, ystep);

        pfp->pen = &futer->screen->palette->pen(paletteindex, 1);
        futer_drawstuff_add_primitive(
            drawstuffp, (futer_primitive *) pfp
        );
        paletteindex++;
    }

    yoff = ystep;
    x    = 0;
    y    = ystep;

    for (int yi = 0; yi < PROWS; yi++) {
        for (int xi = 0; xi < PCOLS; xi++) {
            pfp = futer_polyfill_new(4);

            futer_polyfill_add_point(pfp, x, y);
            futer_polyfill_add_point(pfp, x + xstep, y);
            futer_polyfill_add_point(pfp, x + xstep, y + ystep);
            futer_polyfill_add_point(pfp, x, y + ystep);



            pfp->pen = &futer->screen->palette->pen(paletteindex, 1);

            paletteindex++;

            futer_drawstuff_add_primitive(
                drawstuffp, (futer_primitive *) pfp
            );

            x += xstep;
        }
        if (!(yi % 2)) y = ystep + (6 + (yi / 2)) * ystep;
        else y = ystep + ystep + (yi / 2) * ystep;
        x = 0;
    }

    for (int i = 0; i < 16; i++) {
        pfp = futer_polyfill_new(4);

        futer_polyfill_add_point(pfp, i * xstep, ystep * (PROWS + 1));
        futer_polyfill_add_point(
            pfp, i * xstep + xstep, ystep * (PROWS + 1)
        );
        futer_polyfill_add_point(
            pfp, i * xstep + xstep, ystep * (PROWS + 2)
        );
        futer_polyfill_add_point(pfp, i * xstep, ystep * (PROWS + 2));

        pfp->pen = &futer->screen->palette->pen(paletteindex, 1);
        futer_drawstuff_add_primitive(
            drawstuffp, (futer_primitive *) pfp
        );
        paletteindex++;
    }
}

void poke_drawstuff(futer_generic *p, futer_event_t *e) {
    render_glyphs();
    futer_drawable_request_refresh(drawstuffp);
}


void DONOTrender_glyphs() {
    futer_offset_t *off;
    char *fubuf;
    int gi;

    gi    = basegi * X_SQUARES * Y_SQUARES;

    fubuf = malloc(32);

    off   = futer_offset_new(0, 0);

    for (int yi = 0; yi < Y_SQUARES; yi++) {
        for (int xi = 0; xi < X_SQUARES; xi++) {
            futer_font_hershey_glyph_t *glyfp;
            futer_polyline_t **plp;
            futer_primitives_t *label;
            futer_string_t *labelstr;
            futer_extents *extents;
            int extra_yoff;

            glyfp = futer_font_hershey_glyph_get_by_index(gi);

            if (!glyfp) break;

            if (glyfp->meta->desc) extra_yoff = 16;
            else extra_yoff = 0;

            plp = futer_polylines_copy(
                glyfp->meta->polylines, glyfp->meta->npolylines
            );

            off->xoff = xi * 144 + 64;
            off->yoff = yi * 160 + 72 - extra_yoff;

            futer_scale_polylines(plp, 0xFF, glyfp->meta->npolylines);
            futer_move_polylines(plp, off, glyfp->meta->npolylines);

            for (int pli = 0; pli < glyfp->meta->npolylines; pli++)
                futer_drawstuff_add_primitive(
                    drawstuffp, (futer_primitive *) plp[pli]
                );

            sprintf(fubuf, "%04d", gi);

            labelstr = futer_string_new(fubuf);
            extents  = futer_render_text_get_real_extents(
                labelstr, futer_font_get_by_index(1), 0x40
            );
            label = futer_render_text(
                labelstr,
                futer_font_get_by_index(1),
                &futer->screen->palette->pen(FUTER_WHITE, 1),
                0x40,
                off->xoff - ((extents->right - extents->left) / 2),
                off->yoff + 56
            );
            free(extents);
            for (int pri = 0; pri < label->nprimitives; pri++)
                futer_drawstuff_add_primitive(
                    drawstuffp,
                    (futer_primitive *) label->primitives[pri]
                );

            futer_primitives_destroy(label);
            futer_string_destroy(labelstr);

            if (glyfp->meta->desc) {
                sprintf(fubuf, "%s", glyfp->meta->desc);

                labelstr = futer_string_new(fubuf);
                extents  = futer_render_text_get_real_extents(
                    labelstr, futer_font_get_by_index(1), 0x40
                );

                label = futer_render_text(
                    labelstr,
                    futer_font_get_by_index(1),
                    &futer->screen->palette->pen(FUTER_WHITE, 1),
                    0x40,
                    off->xoff - ((extents->right - extents->left) / 2),
                    off->yoff + 72
                );

                free(extents);
                for (int pri = 0; pri < label->nprimitives; pri++)
                    futer_drawstuff_add_primitive(
                        drawstuffp,
                        (futer_primitive *) label->primitives[pri]
                    );

                futer_primitives_destroy(label);
                futer_string_destroy(labelstr);
            }

            gi++;
        }
    }
    free(fubuf);
    free(off);
}

void map_cb(futer_window_t *fwp) {
    basegi = 0;

    debugprintf(D_YAY "in map callback\n");

    futer_drawable_asprintf(
        fwp,
        30,
        30,
        FUTER_BASE_SCALE,
        "can't won't shouldn't didn't\nThe goddamn printf() function can now do\nNEWLINES which sure is nice,\ntho looks like I broke\nthe buttons\nbut I'll fix that later"
    );

    futer_drawable_asprintf(
        fwp,
        30,
        260,
        FUTER_BASE_SCALE / 2,
        "also wtf is that apostrophe doing that low"
    );

    /* render_glyphs();*/
}

void next_gi(futer_generic *p, futer_event_t *e) {
    if (!(basegi * X_SQUARES * Y_SQUARES > 1610)) {
        basegi++;

        futer_drawstuff_clear(drawstuffp);
        render_glyphs();
        futer_drawable_request_refresh((futer_drawable_t *) grid);
        futer_drawable_request_refresh((futer_drawable_t *) drawstuffp);
    }
}

void prev_gi(futer_generic *p, futer_event_t *e) {
    if (basegi != 0) {
        basegi--;

        futer_drawstuff_clear(drawstuffp);
        render_glyphs();
        futer_drawable_request_refresh((futer_drawable_t *) grid);
        futer_drawable_request_refresh((futer_drawable_t *) drawstuffp);
    }
}

int main(int argc, char **argv) {
    futer_size_t *sizep;
    futer_position_t *positionp;
    futer_button *quit_button, *ok_button, *next_button, *prev_button;
    char **buf;

    calloc_and_check(buf, 1, sizeof(char *));

    futer_init("the neverending test cycle");

    mainwin = futer_window_create(
        /* futer_size_new(X_SQUARES * 144 + 32, Y_SQUARES * 160 + 128), */
        futer_size_new(800, 380),
        futer_position_new(0, 0, 0, 0, 0, 0)
    );

    quit_button = futer_button_create(NULL);

    futer_button_set_label(quit_button, futer_string_new("Quit"));
    quit_button->set_size(
        (futer_drawable_t *) quit_button, futer_size_new(128, 48)
    );
    quit_button->set_position(
        (futer_drawable_t *) quit_button,
        futer_position_new(
            0,
            0,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_RIGHT,
            FUTER_POS_V_BOTTOM
        )
    );

    futer_window_add_child(mainwin, (futer_drawable_t *) quit_button);

    quit_button->click = quit;

    ok_button          = futer_button_create(NULL);

    futer_button_set_label(ok_button, futer_string_new("OK"));
    ok_button->set_size(
        (futer_drawable_t *) ok_button, futer_size_new(128, 48)
    );
    ok_button->set_position(
        (futer_drawable_t *) ok_button,
        futer_position_new(
            0,
            0,
            FUTER_X_ORIGIN_LEFT,
            FUTER_Y_ORIGIN_TOP,
            FUTER_POS_H_LEFT,
            FUTER_POS_V_BOTTOM
        )
    );

    futer_window_add_child(mainwin, (futer_drawable_t *) ok_button);

    /* ok_button->click = ok; */

#if 0

    prev_button        = futer_button_create(NULL);

    futer_button_set_label(prev_button, futer_string_new("Previous"));
    futer_button_set_size(prev_button, futer_size_new(200, 64));
    futer_button_set_position(
        prev_button, futer_position_new(
                         0, 0, FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                         FUTER_POS_H_LEFT, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable *) prev_button);

    next_button = futer_button_create(NULL);

    futer_button_set_label(next_button, futer_string_new("Next"));
    futer_button_set_size(next_button, futer_size_new(200, 64));
    futer_button_set_position(
        next_button, futer_position_new(
                         0, 0, FUTER_X_ORIGIN_LEFT, FUTER_Y_ORIGIN_TOP,
                         FUTER_POS_H_CENTER, FUTER_POS_V_BOTTOM));

    futer_window_add_child(mainwin, (futer_drawable *) next_button);

    /* next_button->click = next_gi; */
    next_button->click = poke_drawstuff;
    prev_button->click = prev_gi;

    next_button->click = next_font;
    prev_button->click = previous_font;

    glyph              = futer_text_create("futer IS here NOW 2025...");
    glyphstyle         = futer_style_new(NULL);
    glyph->set_style((futer_drawable *) glyph, glyphstyle);
    glyph->scale = 0xff;

    futer_drawable_set_size((futer_drawable *) glyph,
                            futer_size_new(500, 500));
    futer_drawable_set_position(
        (futer_drawable *) glyph,
        futer_position_new(0, 100, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_RIGHT,
                           FUTER_POS_V_ABS));

    futer_window_add_child(mainwin, (futer_drawable *) glyph);

    glyphname = futer_text_create("test");

    futer_text_set_align(glyphname, FUTER_ALIGN_CENTER);

    futer_drawable_set_size((futer_drawable *) glyphname,
                            futer_size_new(500, 64));
    futer_drawable_set_position(
        (futer_drawable *) glyphname,
        futer_position_new(0, 0, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_CENTER,
                           FUTER_POS_V_TOP));

    futer_window_add_child(mainwin, (futer_drawable *) glyphname);

    futer_binding_add((futer_drawable *) glyphname,
                      (void *) &glyph->style->font, 8, glyphname_cb,
                      NULL);

    eminfo = futer_text_create(NULL);

    exdn   = futer_text_create("test");
    exup   = futer_text_create("test");
    exl    = futer_text_create("test");
    exr    = futer_text_create("test");

    futer_binding_add((futer_drawable *) exdn,
                      (void *) &glyph->extents->down, 2, extent_cb,
                      strdup("down"));

    futer_binding_add((futer_drawable *) exup,
                      (void *) &glyph->extents->up, 2, extent_cb,
                      strdup("up"));

    futer_binding_add((futer_drawable *) exl,
                      (void *) &glyph->extents->left, 2, extent_cb,
                      strdup("left"));

    futer_binding_add((futer_drawable *) exr,
                      (void *) &glyph->extents->right, 2, extent_cb,
                      strdup("right"));

    futer_binding_add((futer_drawable *) eminfo,
                      (void *) &glyph->style->font, 8, em_cb, NULL);

    exdn->scale = 0x30;
    exup->scale = 0x30;
    exl->scale  = 0x30;
    exr->scale  = 0x30;

    futer_drawable_set_size((futer_drawable *) exdn,
                            futer_size_new(200, 32));
    futer_drawable_set_size((futer_drawable *) exup,
                            futer_size_new(200, 32));
    futer_drawable_set_size((futer_drawable *) exl,
                            futer_size_new(200, 32));
    futer_drawable_set_size((futer_drawable *) exr,
                            futer_size_new(200, 32));

    y = 164 + exup->style->font->em;
    futer_drawable_set_position(
        (futer_drawable *) exup,
        futer_position_new(0, y, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_ABS));
    y += 32 + exup->style->font->em;
    futer_drawable_set_position(
        (futer_drawable *) exdn,
        futer_position_new(0, y, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_ABS));
    y += 32 + exup->style->font->em;
    futer_drawable_set_position(
        (futer_drawable *) exl,
        futer_position_new(0, y, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_ABS));
    y += 32 + exup->style->font->em;
    futer_drawable_set_position(
        (futer_drawable *) exr,
        futer_position_new(0, y, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_ABS));

    futer_text_set_align(eminfo, FUTER_ALIGN_LEFT);
    futer_drawable_set_size((futer_drawable *) eminfo,
                            futer_size_new(200, 64));
    futer_drawable_set_position(
        (futer_drawable *) eminfo,
        futer_position_new(0, 100, FUTER_X_ORIGIN_LEFT,
                           FUTER_Y_ORIGIN_TOP, FUTER_POS_H_LEFT,
                           FUTER_POS_V_ABS));

    futer_window_add_child(mainwin, (futer_drawable *) eminfo);
    futer_window_add_child(mainwin, (futer_drawable *) exup);
    futer_window_add_child(mainwin, (futer_drawable *) exdn);
    futer_window_add_child(mainwin, (futer_drawable *) exl);
    futer_window_add_child(mainwin, (futer_drawable *) exr);


#endif
    /* sizep     = futer_size_new(144 * X_SQUARES, 160 * Y_SQUARES); */
    sizep     = futer_size_new(PCOLS * PXSTEP, (PROWS + 3) * PYSTEP);
    positionp = futer_position_new(
        0, 0, 0, 0, FUTER_POS_H_CENTER, FUTER_POS_V_TOP
    );

#if 0
    grid = futer_grid_new(sizep, positionp, X_SQUARES, Y_SQUARES, 0,
                          FUTER_GRIDOPT_NONE);

    futer_drawable_set_pen((futer_drawable *) grid, 0,
                           &futer->screen->palette->pen(FUTER_GRAY, 1));

    futer_window_add_child(mainwin, grid);

    drawstuffp = futer_drawstuff_new(sizep, positionp);
    futer_drawable_set_pen(
        (futer_drawable *) drawstuffp, 0,
        &futer->screen->palette->pen(FUTER_WHITE, 1));
    futer_window_add_child(mainwin, drawstuffp);

#endif

#if 0
    colorpicker = futer_colorpicker_new(sizep, positionp, 0);
    futer_window_add_child(mainwin, colorpicker);
#endif

    futer_window_set_title(mainwin, futer_string_new("Color picker"));


    mainwin->map_callback = map_cb;

    futer_window_map(mainwin);

    if (!mainwin->state->error) futer_is_now();
    else eprintf("error :( mainwin: %d\n", mainwin->state->error);
}
