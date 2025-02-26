#include "futer.h"
#include "../os.h"
#include "../x11.h"
#include "hershey.h"
#include "x11str.h"
#include "smallstamps.h"

#include "drawinfo.h"
#include "print.h"
#include "event.h"

#include <xcb/xcb.h>
#include <xcb/xcb_aux.h>
#include <xcb/xcb_atom.h>
#include <xcb/xproto.h>
#include <xcb/xcb_icccm.h>

futer_screen *fuscreen;

uint32_t futid_create(void) {
    static uint32_t futid;

    return futid++;
}

futer_palette *futer_palette_init(void) {
    futer_palette *ret;

    calloc_and_check(ret, 1, sizeof(futer_palette));

    ONE_OF_FUTYPE(ret, FUTYPE_PALETTE);

    ret->rgb[FUTER_BLACK]   = FUTER_EGA_BLACK;
    ret->rgb[FUTER_BLUE]    = FUTER_EGA_BLUE;
    ret->rgb[FUTER_GREEN]   = FUTER_EGA_GREEN;
    ret->rgb[FUTER_CYAN]    = FUTER_EGA_CYAN;
    ret->rgb[FUTER_RED]     = FUTER_EGA_RED;
    ret->rgb[FUTER_PURPLE]  = FUTER_EGA_PURPLE;
    ret->rgb[FUTER_BROWN]   = FUTER_EGA_BROWN;
    ret->rgb[FUTER_LTGRAY]  = FUTER_EGA_LTGRAY;
    ret->rgb[FUTER_GRAY]    = FUTER_EGA_GRAY;
    ret->rgb[FUTER_LTBLUE]  = FUTER_EGA_LTBLUE;
    ret->rgb[FUTER_LTGREEN] = FUTER_EGA_LTGREEN;
    ret->rgb[FUTER_LTCYAN]  = FUTER_EGA_LTCYAN;
    ret->rgb[FUTER_PINK]    = FUTER_EGA_PINK;
    ret->rgb[FUTER_MAGENTA] = FUTER_EGA_MAGENTA;
    ret->rgb[FUTER_YELLOW]  = FUTER_EGA_YELLOW;
    ret->rgb[FUTER_WHITE]   = FUTER_EGA_WHITE;

    return ret;
}

void futer_palette_gc_init(futer_palette *palette, futer_window *fwp) {
    uint32_t mask;
    uint32_t values[2];

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;

    for (int colour = 0; colour < FUTER_PALETTE_COLOURS; colour++) {
        for (int weight = 0; weight < FUTER_LINE_WEIGHTS; weight++) {
            values[0] = palette->rgb[colour];
            values[1] = weight;

            palette->pen(colour, weight) =
                xcb_generate_id(fwp->screen->xcb_conn);
            xcb_create_gc(fwp->screen->xcb_conn,
                          palette->pen(colour, weight), fwp->win, mask,
                          values);
        }
    }
}

xcb_pixmap_t *futer_stipple_init(void) {
    xcb_point_t *points;
    xcb_pixmap_t *ret;
    xcb_gcontext_t stipple_gc;
    uint32_t mask, values[3];

    mask = XCB_GC_BACKGROUND | XCB_GC_FOREGROUND;

#if 0
    values[0]  = fuscreen->xcb_screen->black_pixel;
    values[1]  = fuscreen->xcb_screen->white_pixel;
#endif
    values[0]  = 0;
    values[1]  = 1;

    stipple_gc = xcb_generate_id(fuscreen->xcb_conn);
    xcb_create_gc(fuscreen->xcb_conn, stipple_gc,
                  fuscreen->xcb_screen->root, mask, values);

    calloc_and_check(ret, 1, sizeof(xcb_pixmap_t));

    *ret = xcb_generate_id(fuscreen->xcb_conn);

    calloc_and_check(points, 32, sizeof(xcb_point_t));

    for (int i = 0; i < 32; i++) {
        points[i].x = i % 8;
        points[i].y = (i / 8) * 2;
    }

    xcb_create_pixmap(fuscreen->xcb_conn, 1, *ret,
                      fuscreen->xcb_screen->root, 8, 8);

    xcb_flush(fuscreen->xcb_conn);
    futer_check_xcb_error();

    xcb_poly_point(fuscreen->xcb_conn, XCB_COORD_MODE_ORIGIN, *ret,
                   stipple_gc, 32, points);

    return ret;
}

void futer_init(void) {
    xcb_screen_iterator_t iter;
    int *screen_number;

    calloc_and_check(screen_number, 1, sizeof(int));

    *screen_number = 0;

    futer_event_init(FUTER_EVSYS_Q_LEN);

    calloc_and_check(fuscreen, 1, sizeof(futer_screen));

    fuscreen->xcb_conn = xcb_connect(NULL, screen_number);

    iter = xcb_setup_roots_iterator(xcb_get_setup(fuscreen->xcb_conn));

    for (; iter.rem; --(*screen_number), xcb_screen_next(&iter))
        if (*screen_number == 0) {
            fuscreen->xcb_screen = iter.data;
            break;
        }

    free(screen_number);

    if (!fuscreen->xcb_screen)
        NOPE("iterator can not find a screen");

    fuscreen->width      = fuscreen->xcb_screen->width_in_pixels;
    fuscreen->height     = fuscreen->xcb_screen->height_in_pixels;
    fuscreen->root_depth = fuscreen->xcb_screen->root_depth;

    calloc_and_check(fuscreen->windows, FUTER_INITIAL_WINDOWS,
                     sizeof(futer_window *));
    fuscreen->awindows = FUTER_INITIAL_WINDOWS;

    fuscreen->palette  = futer_palette_init();

    dprintf(D_MISC "screen %d: %d x %d pixels, %d bpp\n",
            fuscreen->xcb_screen->root, fuscreen->width,
            fuscreen->height, fuscreen->root_depth);

    futer_font_hershey_init(NULL);

#if 0
    fuscreen->stipple = futer_stipple_init();
#endif
}

void futer_add_window(futer_window *fwp) {
    if (fuscreen->awindows == fuscreen->nwindows) {
        reallocarray_and_check(fuscreen->windows,
                               fuscreen->nwindows * 2,
                               sizeof(futer_window *));
    }

    fuscreen->windows[fuscreen->nwindows] = fwp;
    fuscreen->nwindows++;
}

void futer_recalc_all_windows(void) {
    for (int i = 0; i < fuscreen->nwindows; i++)
        futer_window_recalc(fuscreen->windows[i]);
}

void futer_draw_all_windows(void) {
    for (int i = 0; i < fuscreen->nwindows; i++)
        futer_window_draw(fuscreen->windows[i]);
}

futer_window *futer_get_window_by_xcb_id(xcb_window_t wid) {
    futer_window *ret;
    for (int i = 0; i < fuscreen->nwindows; i++)
        if (fuscreen->windows[i] && fuscreen->windows[i]->win == wid)
            return fuscreen->windows[i];

    return NULL;
}

futer_screen *futer_get_screen(void) { return fuscreen; }

void futer_deinit(void) { dprintf(D_MISC "...see you?\n"); }

void futer_yield(void) {
    xcb_generic_event_t *e;
    xcb_expose_event_t *expose;
    xcb_mapping_notify_event_t *mapnotify;
    xcb_configure_notify_event_t *cfgnotify;
    xcb_button_press_event_t *button_event;
    xcb_resize_request_event_t *resreq;
    xcb_visibility_notify_event_t *visnot;
    futer_window *fwp;
    futer_event *fep;

    while ((e = xcb_wait_for_event(fuscreen->xcb_conn))) {
        dprintf(D_X "Received event: %s from %s\n",
                futer_xevent_to_str(e->response_type & ~0x80),
                (e->response_type & 0x80) ? "a client via SendEvent"
                                          : "the server");
        futer_events_process();
        switch (e->response_type & ~0x80) {
        case XCB_EXPOSE:
            expose = (xcb_expose_event_t *) e;

            fwp    = futer_get_window_by_xcb_id(expose->window);

            if (fwp) {
                futer_window_draw(fwp);
            } else {
                dprintf(D_X "Expose event for unknown window %d\n",
                        expose->window);
            }

            break;
        case XCB_RESIZE_REQUEST:
            resreq = (xcb_resize_request_event_t *) e;
            fwp    = futer_get_window_by_xcb_id(resreq->window);

            if (fwp) {
                if (resreq->width != fwp->size->width
                    || resreq->height != fwp->size->height) {
                    fwp->size->width  = resreq->width;
                    fwp->size->height = resreq->height;
                }
                futer_window_recalc(fwp);
                futer_window_draw(fwp);
            } else {
                dprintf(D_X
                        "ResizeRequest event for unknown window %d\n",
                        resreq->window);
            }
            break;
        case XCB_VISIBILITY_NOTIFY:
            visnot = (xcb_visibility_notify_event_t *) e;
            fwp    = futer_get_window_by_xcb_id(visnot->window);

            if (fwp) {
                futer_window_recalc(fwp);
                futer_window_draw(fwp);
            } else {
                dprintf(
                    D_X
                    "VisibilityNotify event for unknown window %d\n",
                    visnot->window);
            }
            break;
        case XCB_CONFIGURE_NOTIFY:
            cfgnotify = (xcb_configure_notify_event_t *) e;

            fwp       = futer_get_window_by_xcb_id(cfgnotify->window);

            if (fwp) {
                if (cfgnotify->width != fwp->size->width
                    || cfgnotify->height != fwp->size->height) {
                    fwp->size->width  = cfgnotify->width;
                    fwp->size->height = cfgnotify->height;
                }
                futer_window_recalc(fwp);
                futer_window_draw(fwp);
            } else {
                dprintf(D_X
                        "ConfigureNotify event for unknown window %d\n",
                        cfgnotify->window);
            }
            break;
        case XCB_BUTTON_PRESS:
        case XCB_BUTTON_RELEASE:
            button_event = (xcb_button_press_event_t *) e;
            fwp = futer_get_window_by_xcb_id(button_event->event);
            if (fwp) {
                fep = futer_event_new(
                    (e->response_type == XCB_BUTTON_PRESS)
                        ? FUTER_E_BUTTON_PRESS
                        : FUTER_E_BUTTON_RELEASE);
                fep->pos  = futer_position_new(button_event->event_x,
                                               button_event->event_y, 0,
                                               0, 0, 0);
                fep->data = fwp;
#if 0
		futer_window_process_event(fwp, fep);
		free(fep->pos);
                free(fep);
#endif
                futer_event_add(fep);
            } else {
                dprintf(
                    D_X
                    "ButtonPress/ButtonRelease event for unknown window %d\n",
                    button_event->event);
            }
            break;
        default:
            break;
        }
        futer_events_process();
        xcb_flush(fuscreen->xcb_conn);
        futer_check_xcb_error();
        free(e);
    }
}

futer_colormap *futer_get_default_colormap(void) {
    static futer_colormap *default_colormap;

    if (!default_colormap) {
        calloc_and_check(default_colormap, 1, sizeof(futer_colormap));

        default_colormap->bg  = EGA_BLACK;
        default_colormap->fg  = EGA_WHITE;
        default_colormap->ooh = EGA_DARK_GREEN;
        default_colormap->wow = EGA_GREEN;
        default_colormap->yay = EGA_BLUE;
        default_colormap->nay = EGA_RED;
    }

    return default_colormap;
}

static futer_style *futer_default_style;

futer_style *futer_get_default_style(void) {
    if (!futer_default_style) {
        calloc_and_check(futer_default_style, 1, sizeof(futer_style));

        ONE_OF_FUTYPE(futer_default_style, FUTYPE_STYLE);

        futer_default_style->button_border_width =
            FUTER_DEFAULT_STYLE_BUTTON_BORDER_WIDTH;
        futer_default_style->border_width =
            FUTER_DEFAULT_STYLE_BORDER_WIDTH;
        futer_default_style->margin   = FUTER_DEFAULT_STYLE_MARGIN;
        futer_default_style->padding  = FUTER_DEFAULT_STYLE_PADDING;

        futer_default_style->colormap = futer_get_default_colormap();

        if (!futer_default_style->colormap)
            NOPE("colormap NULL");

        futer_default_style->font =
            futer_font_hershey_superclass_get_by_index(16);

        if (!futer_default_style->font)
            NOPE("font NULL");
    }

    return futer_default_style;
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

futer_state *futer_state_new(void) {
    futer_state *ret;

    calloc_and_check(ret, 1, sizeof(futer_state));

    ONE_OF_FUTYPE(ret, FUTYPE_STATE);

    return ret;
}

futer_style *futer_style_new(futer_style *fsp) {
    futer_style *ret;

    if (fsp)
        FUCHECK(fsp, FUTYPE_STYLE);
    else
        fsp = futer_get_default_style();

    calloc_and_check(ret, 1, sizeof(futer_style));

    ONE_OF_FUTYPE(ret, FUTYPE_STYLE);

    futer_style_copy_values(ret, fsp);

    return ret;
}

void futer_style_copy_values(futer_style *dst, futer_style *src) {
    FUCHECK(dst, FUTYPE_STYLE);
    FUCHECK(src, FUTYPE_STYLE);

    dst->button_border_width = src->button_border_width;
    dst->border_width        = src->border_width;
    dst->font                = src->font;
    dst->margin              = src->margin;
    dst->colormap            = src->colormap;

    for (int i = 0; i < 256; i++)
        dst->eems[i] = src->eems[i];
}

futer_point *futer_point_new(int16_t x, int16_t y) {
    futer_point *ret;

    calloc_and_check(ret, 1, sizeof(futer_point));

    ret->x = x;
    ret->y = y;

    return ret;
}

futer_size *futer_size_new(uint16_t width, uint16_t height) {
    futer_size *ret;

    calloc_and_check(ret, 1, sizeof(futer_size));

    OF_FUTYPE(ret, FUTYPE_SIZE);

    ret->width  = width;
    ret->height = height;

    return ret;
}

void futer_draw(futer_drawable **fdpp, size_t n) {
    futer_window *fwp;
    int16_t currx, curry, maxx, maxy;
    static uint64_t time_spent;
    uint64_t t_start;
    xcb_point_t tline[1024];
    xcb_rectangle_t trect[1024];

    if (!fdpp || !n)
        return;

    t_start = micros();

    dprintf(D_MISC "drawing %ld drawables\n", n);

    for (int i = 0; i < n; i++) {
        futer_polyfill *pfp;
        futer_polyline *plp;
        futer_polyrect *prp;
        futer_position *pp;

        if (!fdpp[i])
            NOPE("will not draw a NULL");

        if (!fdpp[i]->_drawinfo) {
            dprintf(D_MISC
                    "skipping futid %d because of missing drawinfo\n",
                    fdpp[i]->futid);
            continue;
        }

        memset(&tline, 0, sizeof tline);
        memset(&trect, 0, sizeof trect);

        if (fdpp[i]->_drawinfo->flags == FUTER_DRAWINFO_CLEAR) {
            futer_clear(fdpp[i], fdpp[i]->window);
        }

        pp = fdpp[i]->position;

        for (int n = 0; n < fdpp[i]->_drawinfo->primitives->nprimitives;
             n++) {
            if (!fdpp[i]->_drawinfo->primitives->primitives[n])
                NOPE("NULL drawable");

            switch (
                fdpp[i]->_drawinfo->primitives->primitives[n]->futype) {
            case FUTYPE_POLYFILL:
                pfp = (futer_polyfill *) fdpp[i]
                          ->_drawinfo->primitives->primitives[n];

                for (int j = 0; j < pfp->npoints; j++) {
                    tline[j].x = pfp->points[j]->x + pp->eff_x;
                    tline[j].y = pfp->points[j]->y + pp->eff_y;
                }
                xcb_fill_poly(fuscreen->xcb_conn, fdpp[i]->window->win,
                              *pfp->pen, XCB_POLY_SHAPE_COMPLEX,
                              XCB_COORD_MODE_ORIGIN, pfp->npoints,
                              tline);
                break;
            case FUTYPE_POLYLINE:
                plp = (futer_polyline *) fdpp[i]
                          ->_drawinfo->primitives->primitives[n];

                for (int j = 0; j < plp->npoints; j++) {
                    tline[j].x = plp->points[j]->x + pp->eff_x;
                    tline[j].y = plp->points[j]->y + pp->eff_y;
                }
                xcb_poly_line(fuscreen->xcb_conn, XCB_COORD_MODE_ORIGIN,
                              fdpp[i]->window->win, *plp->pen,
                              plp->npoints, tline);
                break;
            case FUTYPE_POLYRECT:
                prp = (futer_polyrect *) fdpp[i]
                          ->_drawinfo->primitives->primitives[n];

                for (int j = 0; j < prp->nrects; j++) {
                    trect[j].x = prp->rects[j]->x + pp->eff_x;
                    trect[j].y = prp->rects[j]->y + pp->eff_y;
                }
                xcb_poly_rectangle(fuscreen->xcb_conn,
                                   fdpp[i]->window->win, *prp->pen,
                                   prp->nrects, trect);
                break;
            default:
                NOPE("unknown drawable %d",
                     fdpp[i]
                         ->_drawinfo->primitives->primitives[n]
                         ->futype);
            };
        }
        xcb_flush(fdpp[i]->window->screen->xcb_conn);
    }
}

futer_offset *futer_offset_new(int16_t xoff, int16_t yoff) {
    futer_offset *ret;

    calloc_and_check(ret, 1, sizeof(futer_offset));

    OF_FUTYPE(ret, FUTYPE_OFFSET);

    ret->xoff = xoff;
    ret->yoff = yoff;

    return ret;
}

futer_position *futer_position_new(int16_t x, int16_t y,
                                   xorigin x_origin, yorigin y_origin,
                                   hplace horiz_placement,
                                   vplace vert_placement) {
    futer_position *fpp;

    calloc_and_check(fpp, 1, sizeof(futer_position));

    OF_FUTYPE(fpp, FUTYPE_POSITION);

    fpp->x               = x;
    fpp->y               = y;
    fpp->x_origin        = x_origin;
    fpp->y_origin        = y_origin;
    fpp->horiz_placement = horiz_placement;
    fpp->vert_placement  = vert_placement;

    return fpp;
}

void futer_drawable_check(futer_drawable *fdp) {
    if (!IS_FU_DRAWABLE(fdp))
        NOPE("futer_drawable != drawable");

    if (fdp->position)
        fdp->state->error &= ~FUTER_S_POSITION_MISSING;
    else
        fdp->state->error |= FUTER_S_POSITION_MISSING;

    if (fdp->size)
        fdp->state->error &= ~FUTER_S_SIZE_MISSING;
    else
        fdp->state->error |= FUTER_S_SIZE_MISSING;

    if (fdp->style)
        fdp->state->error &= ~FUTER_S_STYLE_MISSING;
    else
        fdp->state->error |= FUTER_S_STYLE_MISSING;
}

void futer_drawable_request_refresh(futer_drawable *fdp) {
    futer_event *fep;

    fdp->state->draw = FUTER_S_NEED_RECALC;

    fep              = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->sender      = fdp;
    futer_event_add(fep);
}

void futer_clear(futer_drawable *fdp, futer_window *fwp) {
    xcb_rectangle_t rect = {fdp->position->eff_x, fdp->position->eff_y,
                            fdp->size->width, fdp->size->height};
    FUCHECK(fwp, FUTYPE_WINDOW);

#if 0
    dprintf(D_MISC "clearing %d, %d   %d x %d\n", fdp->position->eff_x,
            fdp->position->eff_y, fdp->size->width, fdp->size->height);
#endif

#if 1
    xcb_clear_area(fwp->screen->xcb_conn, 0, fwp->win,
                   fdp->position->eff_x, fdp->position->eff_y,
                   fdp->size->width, fdp->size->height);
#else
    xcb_poly_fill_rectangle(fwp->screen->xcb_conn, fwp->win,
                            *fwp->screen->palette->bg, 1, &rect);

    futer_flush();
#endif
}

void futer_drawable_init(futer_drawable *fdp,
                         FUTER_DRAWABLE_REFRESH_CALLBACK) {
    fdp->state       = futer_state_new();

    fdp->_drawinfo   = futer_drawinfo_new(0);

    fdp->style       = futer_get_default_style();
    fdp->state->draw = FUTER_S_NEED_RECALC;

    fdp->scale       = FUTER_BASE_SCALE;

    if (refresh != NULL)
        fdp->refresh = refresh;
}

void futer_drawable_set_position(futer_drawable *fdp,
                                 futer_position *fpp) {
    if (!fpp)
        NOPE("futer_position == NULL");
    fdp->position = fpp;
}

#if 0
void futer_drawable_set_label(futer_drawable *fdp,
                                     futer_string *title) {
    if (!title)
        NOPE("futer_string == NULL");
    fdp->label->text = title;

    return fdp;
}
#endif

void futer_drawable_set_size(futer_drawable *fdp, futer_size *fsp) {
    if (!fsp)
        NOPE("futer_size == NULL");
    fdp->size = fsp;
}

futer_hitbox *futer_hitbox_new(futer_drawable *fdp, futer_size *fsp,
                               futer_position *fpp, int16_t z) {
    futer_hitbox *ret;

    calloc_and_check(ret, 1, sizeof(futer_hitbox));

    OF_FUTYPE(ret, FUTYPE_HITBOX);

    ret->owner = fdp;

    if (fsp) {
        FUCHECK(fsp, FUTYPE_SIZE);
        ret->size = fsp;
    }
    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        ret->position = fpp;
    }

    ret->z = z;

    return ret;
}

futer_event *futer_event_new(futer_event_type type) {
    futer_event *ret;

    calloc_and_check(ret, 1, sizeof(futer_event));
    OF_FUTYPE(ret, FUTYPE_EVENT);

    ret->type = type;
    ret->when = millis();

    return ret;
}

futer_drawable *futer_get_pressed(void) { return fuscreen->pressed; }

void futer_set_pressed(futer_drawable *fdp) {
    if (!fdp)
        NOPE("NULL offered");
    fuscreen->pressed              = fdp;
    fuscreen->pressed->state->draw = FUTER_S_NEED_RECALC;
    fuscreen->pressed->refresh(fuscreen->pressed);
}

futer_drawable *futer_unset_pressed(void) {
    futer_drawable *ppressed;

    ppressed          = fuscreen->pressed;
    fuscreen->pressed = NULL;
    if (!ppressed)
        return NULL;
    ppressed->state->draw = FUTER_S_NEED_RECALC;
    ppressed->refresh(ppressed);
    return ppressed;
}

void futer_flush(void) {
    if (!fuscreen)
        NOPE("no fuscreen?");
    xcb_flush(fuscreen->xcb_conn);
    futer_check_xcb_error();
}

void futer_sync(void) {
    if (!fuscreen)
        NOPE("no fuscreen?");
    xcb_aux_sync(fuscreen->xcb_conn);
    futer_check_xcb_error();
}

void futer_quit(int retval) {
    for (int i = 0; i < fuscreen->nwindows; i++) {
        xcb_unmap_window(fuscreen->xcb_conn, fuscreen->windows[i]->win);
    }
    xcb_disconnect(fuscreen->xcb_conn);
    dprintf("\n\t\t" D_WOW "kthxbai " D_WOW "\n\n");
    exit(retval);
    __builtin_unreachable();
}
