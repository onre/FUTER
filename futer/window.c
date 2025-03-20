#include "futer.h"
#include "fucros.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"
#include "gfxbuf.h"

/**
 * fwp->window				actual drawable mapped thing
 * OLD:
 * fwp->xcb_drawable			one buffer
 * fwp->_drawinfo->xcb_drawable		another buffer
 * NEW:
 * fwp->frontbuf			the "front" buffer (default)
 * fwp->backbuf				the "back" buffer (what for?)
 *
 * futer_window_recalc()		iterate subdrawables telling them to
 *					redraw, then figure out a layout
 *
 * futer_window_refresh()		check for redraw/recalc needs of
 *					subdrawables and
 *					act accordingly, finally redrawing
 *					the window on a buffer
 *
 * futer_window_draw()			copy said buffer to screen
 *
 */

void futer_window_recalc(void *p) {
    futer_surface_t *surfacep;
    futer_window_t *windowp;

    _p_to_surfacep;
    _p_to_windowp;

    futer_drawinfo_clear_primitives(windowp->_drawinfo);

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_HITBOX)
            futer_window_update_hitbox(windowp, surfacep->subs[i]);
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_FRAME)
            futer_drawable_add_frame(p, surfacep->subs[i]);
    }
}

/**
 * draw window frontbuf to xcb_window.
 * @param void *p the window
 *
 * checks for FUTER_W_MAPPED and the existence of frontbuf
 */
void futer_window_draw(void *p) {
    futer_window_t *fwp;

    _p_to_fwp;

    if (!(fwp->wstate & FUTER_W_MAPPED)) {
        debugprintf(D_X "won't draw window before it is mapped\n");
        return;
    }

    if (!fwp->window) {
        debugprintf(D_WTF "no window?\n");
        return;
    }

    if (!fwp->front /* && !fwp->_drawinfo->xcb_drawable */) {
        debugprintf(D_WTF "no front?\n");
        return;
    }
    /**
     * move window's own drawinfo code here for frames, possible
     * printed text etc. all that is drawn on top of the frontbuf
     * where all the subdrawables already are.
     */

    fwp->front->v->clear(fwp->front)
        ->v->draw(fwp->front, fwp->_drawinfo, NULL);

    for (int i = 0; i < fwp->nsubs; i++) {
        futer_drawinfo_t *dip =
            fwp->subs[i]->d.get_drawinfo(fwp->subs[i]);

        if (!dip) continue;

        dip->position->x = fwp->subs[i]->position->eff_x;
        dip->position->y = fwp->subs[i]->position->eff_y;

        if (fwp->subs[i]->traits & FUTER_TRAIT_DISPLAY_TEXT)
            fwp->front->v->set_bg_colour(
                fwp->front,
                futer_gimme_rgb(FUTER_COLPURP_TEXTBG, fwp->subs[i])
            );
        else
            fwp->front->v->set_bg_colour(
                fwp->front,
                futer_gimme_rgb(FUTER_COLPURP_TEXTBG, fwp->subs[i])
            );

        if (dip->flags & FUTER_DRAWINFO_CLEAR)
            fwp->front->v->clear_area(
                fwp->front,
                dip->position->x,
                dip->position->y,
                fwp->subs[i]->size->width,
                fwp->subs[i]->size->height
            );

        fwp->front->v->draw(fwp->front, dip, fwp->subs[i]->xmogp);
    }

    /**
     * note to self: draw to window, not to drawable.
     */
    fwp->window->v->copy_area(
        fwp->window,
        fwp->front,
        0,
        0,
        0,
        0,
        fwp->size->width,
        fwp->size->height
    );
}

/**
 * draw a part of window->front to window->window. handy for expose events.
 * @param void *p the window
 * @param int32_t x
 * @param int32_t y
 * @param uint32_t width
 * @param uint32_t height
 *
 * checks for FUTER_W_MAPPED and the existence of frontbuf
 */
void futer_window_draw_partial(
    void *p, int32_t x, int32_t y, uint32_t width, uint32_t height
) {
    futer_window_t *fwp;

    _p_to_fwp;

    if (!(fwp->wstate & FUTER_W_MAPPED)) {
        debugprintf(D_X "won't draw window before it is mapped\n");
        return;
    }

    if (!fwp->window) {
        debugprintf(D_WTF "no window?\n");
        return;
    }

    if (!fwp->front /* && !fwp->_drawinfo->xcb_drawable */) {
        debugprintf(D_WTF "no front?\n");
        return;
    }

    fwp->window->v->copy_area(
        fwp->window, fwp->front, x, y, x, y, width, height
    );
}

static inline int
in_hitbox(futer_position_t *pp, futer_hitbox_t *fhbp) {
    return (pp->x > fhbp->position->eff_x
            && pp->x < fhbp->position->eff_x + fhbp->size->width)
           && (pp->y > fhbp->position->eff_y
               && pp->y < fhbp->position->eff_y + fhbp->size->height);
}

void futer_window_resize(futer_window_t *fwp) {
#if 0
    uint32_t values[2];
    FUCHECK(fwp, FUTYPE_WINDOW);

    values[0] = fwp->size->width;
    values[1] = fwp->size->height;

    xcb_configure_window(
        futer->screen->xcb_conn,
        fwp->xcb_window,
        XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT,
        values
    );
#endif
}

void futer_window_clear(futer_window_t *fwp) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    fwp->window->v->clear(fwp->window);
}

void futer_window_clear_rect(
    futer_window_t *fwp, int16_t x, int16_t y, uint16_t width,
    uint16_t height
) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    fwp->window->v->clear_area(fwp->window, x, y, width, height);
}

futer_window_t *futer_window_map(futer_window_t *fwp) {

    FUCHECK(fwp, FUTYPE_WINDOW);

    if (fwp->state->draw & FUTER_S_MUST_RECALC)
        futer_window_recalc((futer_drawable_t *) fwp);

    if (!(fwp->size->width)) fwp->state->error |= FUTER_S_SIZE_MISSING;
    if (!(fwp->size->height)) fwp->state->error |= FUTER_S_SIZE_MISSING;
    if (!(fwp->style)) fwp->state->error |= FUTER_S_STYLE_MISSING;
    if (!(fwp->position)) fwp->state->error |= FUTER_S_POSITION_MISSING;

    if (fwp->state->error
        & (FUTER_S_SIZE_MISSING | FUTER_S_STYLE_MISSING
           | FUTER_S_POSITION_MISSING)) {
        debugprintf(D_PLZ "%d\n", fwp->state->error);
        NOPE("need more config");
    }

    if (!fwp->window) NOPE("window has no window");

    fwp->wstate |= FUTER_W_XCB_CREATED;

    futer_flush();

    if (futer->event_system_state != FUTER_EVSYS_READY)
        futer_events_start();

    return fwp;
}

void futer_window_resized(void *p, futer_event_t *fep) {
    futer_window_t *windowp;

    _p_to_windowp;

    futer_drawable_resized(p, fep);

    windowp->window->width  = windowp->size->width;
    windowp->window->height = windowp->size->height;
    windowp->state->draw |= FUTER_S_MUST_RELAYOUT | FUTER_S_MUST_RECALC
                            | FUTER_S_MUST_REDRAW;
    windowp->s.recalc_recursively(windowp, futer_thread_self());
    windowp->state->draw &= ~FUTER_S_RESIZED;
}

void futer_window_update_hitbox(futer_window_t *fwp, void *p) {
    futer_position_t *positionp;
    futer_hitbox_t *hitboxp;
    futer_drawable_t *fdp;

    _p_to_fdp;
    FUCHECK(fwp, FUTYPE_WINDOW);

    if (!fwp->hitboxes)
        calloc_and_check(
            fwp->hitboxes,
            (fwp->ahitboxes = FUTER_INITIAL_DRAWABLES),
            sizeof(futer_hitbox_t *)
        );

    positionp = futer_position_relative_to(fdp, fwp);
    if (!positionp) NOPE("hitbox reqeuest from outside lineage\n");

    hitboxp = futer_window_get_hitbox(fwp, fdp);

    if (!hitboxp) {
        hitboxp = futer_hitbox_new(fdp, 0, positionp, 0);
        if (fwp->nhitboxes == fwp->ahitboxes)
            reallocarray_and_check(
                fwp->hitboxes,
                (fwp->ahitboxes *= 2),
                sizeof(futer_hitbox_t *)
            );

        fwp->hitboxes[fwp->nhitboxes] = hitboxp;
        fwp->nhitboxes++;
    } else {
        if (hitboxp->position) free(hitboxp->position);
        hitboxp->position = positionp;
    }
}

futer_hitbox_t *
futer_window_get_hitbox(futer_window_t *fwp, futer_drawable_t *fdp) {
    for (int i = 0; i < fwp->nhitboxes; i++)
        if (fwp->hitboxes[i]->owner == fdp) return fwp->hitboxes[i];
    return NULL;
}

void futer_window_map_callback(void *p, futer_event_t *fep) {
    futer_window_t *fwp;

    _p_to_fwp;

    if (fwp->wstate & FUTER_W_NEVER_MAPPED) {

        if (fwp->first_map_callback) fwp->first_map_callback(fwp, fep);
        fwp->wstate &= ~FUTER_W_NEVER_MAPPED;
    }

    fwp->wstate |= FUTER_W_MAPPED;

    if (fwp->map_callback) fwp->map_callback(fwp, fep);

    futer_drawable_allocate_buffers(fwp);

    fwp->d.react(fwp);
}

futer_window_t *
futer_window_set_title(futer_window_t *fwp, futer_string_t *title) {
    FUCHECK(fwp, FUTYPE_WINDOW);
    FUCHECK(title, FUTYPE_STRING);

    if (fwp->title) futer_string_destroy(fwp->title);

    fwp->title = title;

    if (fwp->wstate & FUTER_W_MAPPED)
        xcb_change_property(
            fwp->screen->xcb_conn,
            XCB_PROP_MODE_REPLACE,
            fwp->window->xcb->drawable,
            XCB_ATOM_WM_NAME,
            XCB_ATOM_STRING,
            8,
            fwp->title->len,
            fwp->title->bytes
        );

    return fwp;
}

/* width and height are a ratio, size is two bits from 0=small to 3=huge */
futer_window_t *futer_window_create_proportional(
    uint16_t width, uint16_t height, uint8_t size
) {
    uint32_t unit, divisor, effw, effh, magic, steppedsize, zeromask;

    if (width == 0 || height == 0)
        NOPE("won't divide by zero, don't try that one");

    magic       = 16;
    steppedsize = ((size & 0xf) + 1);
    zeromask    = (0x3f >> ((0xf - (size & 0xf)) >> 2));

    if (futer->screen->width > futer->screen->height)
        unit = (futer->screen->width * (magic - 1)) / magic / magic
               * FUTER_BASE_SCALE;
    else
        unit = (futer->screen->height * (magic - 1)) / magic / magic
               * FUTER_BASE_SCALE;

    if (width > height) divisor = width;
    else divisor = height;

    effw = ((unit * steppedsize) / FUTER_BASE_SCALE * width / divisor)
           & ~zeromask;
    effh = ((unit * steppedsize) / FUTER_BASE_SCALE * height / divisor)
           & ~zeromask;

    return futer_window_create(
        futer_size_new(effw, effh), futer->zero_position
    );
}

futer_window_t *
futer_window_create(futer_size_t *fszp, futer_position_t *fpp) {
    futer_window_t *windowp;

    calloc_and_check(windowp, 1, sizeof(futer_window_t));

    ONE_OF_FUTYPE(windowp, FUTYPE_WINDOW);

    windowp->screen = futer->screen;

    futer_drawable_init(windowp);

    futer_surface_init(windowp);

    windowp->d.process_event = futer_window_process_event;
    windowp->d.recalc        = futer_window_recalc;
    windowp->d.redraw        = futer_window_draw;

    windowp->d.resized       = futer_window_resized;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        windowp->d.set_size((futer_drawable_t *) windowp, fszp);
    }

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        windowp->d.set_position((futer_drawable_t *) windowp, fpp);
    }

    windowp->style   = futer->style;

    windowp->surface = (futer_drawable_t *) windowp;

    futer_drawable_allocate_buffers(windowp);

    windowp->window = futer_gfxbuf_new(
        windowp,
        windowp->size->width,
        windowp->size->height,
        _root_bpp_t,
        FUTER_GFXBUF_XCB,
        FUTER_GFXBUF_PURPOSE_WINDOW
    );

    /* set states so that a full cycle through all the reaction stages
     * is guaranteed once we can actually draw on something.
     */
    windowp->wstate = FUTER_W_INITIALIZED | FUTER_W_XCB_CREATED
                      | FUTER_W_NEVER_MAPPED;

    windowp->state->draw = FUTER_S_MUST_RELAYOUT | FUTER_S_MUST_RECALC
                           | FUTER_S_MUST_REDRAW;

    /* a window is a surface.
     */
    windowp->traits = FUTER_TRAIT_SURFACE;

    futer_add_window(windowp);

    return windowp;
}

void futer_window_process_event(void *p, futer_event_t *fep) {
    futer_drawable_t *prevp;
    futer_window_t *fwp;
    futer_event_t *nfep;
    futer_rect_t *rectp;

    _p_to_fwp;

    switch (fep->type) {
    case FUTER_E_EXPOSED:
        rectp = (futer_rect_t *) fep->data;
        futer_surface_recalc_recursively(fwp, fwp);
        futer_window_draw_partial(
            fwp, rectp->x, rectp->y, rectp->width, rectp->height
        );
        break;
    case FUTER_E_BUTTON_PRESS:
        for (int i = 0; i < fwp->nhitboxes; i++) {
            if (fwp->hitboxes[i]->owner->state->visibility
                    == FUTER_V_VISIBLE
                && in_hitbox(fep->position, fwp->hitboxes[i])) {

                if (fep->code == 1) {
                    futer_set_focused(fwp->hitboxes[i]->owner);
                    futer_set_pressed(fwp->hitboxes[i]->owner);
                }

                nfep         = futer_event_copy(fep);
                nfep->target = fwp->hitboxes[i]->owner;

                futer_event_add(nfep, fwp);
                break;
            }
        }
        break;
    case FUTER_E_BUTTON_RELEASE:
        if (fep->code < 4) {
            prevp = futer_unset_pressed();
            if (prevp && prevp->d.process_event) {
                nfep         = futer_event_copy(fep);
                nfep->target = prevp;

                futer_event_add(nfep, fwp);
            }
        }
        break;
    case FUTER_E_RESIZED:
        FUCHECK(fep->data, FUTYPE_SIZE);
        fwp->d.set_size(fwp, (futer_size_t *) fep->data);
        futer_drawable_allocate_buffers(fwp);
        fwp->state->draw |= FUTER_S_MUST_RELAYOUT;
        break;
    case FUTER_E_KEYUP:
    case FUTER_E_KEYDOWN:
        break;
    case FUTER_E_MAPPED:
        futer_window_map_callback(fwp, fep);
        futer_surface_recalc_recursively(fwp, futer_thread_self());
        fwp->state->draw |= FUTER_S_MUST_UPDATE | FUTER_S_MUST_REDRAW;
        break;
    case FUTER_E_REFRESH_REQUEST:
    case FUTER_E_REDRAW_REQUEST:
        debugprintf(D_WTF "<< legacy redraw/refresh event >>\n");
        break;
    case FUTER_E_PROVOCATION:
        fwp->state->draw |= FUTER_S_MUST_UPDATE;
        break;
    default:
        debugprintf(
            D_MISC
            "got an event but don't know what to do with it so I'll destroy it\n"
        );
        futer_event_destroy(fep);
    }

    fwp->d.react(fwp);

    futer_flush();
}
