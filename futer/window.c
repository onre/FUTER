#include "futer.h"
#include "fucros.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"

/**
 * fwp->window				actual drawable mapped thing
 * OLD:
 * fwp->xcb_drawable			one buffer
 * fwp->_drawinfo->xcb_drawable		another buffer
 * NEW:
 * fwp->frontbuf			the "front" buffer (default)
 * fwp->backbuf				the "back" buffer (what for?)
 *
 * futer_window_recalc()		iterate children telling them to
 *					redraw, then figure out a layout
 *
 * futer_window_refresh()		check for redraw/recalc needs of
 *					chilren and
 *					act accordingly, finally redrawing
 *					the window on a buffer
 *
 * futer_window_draw()			copy said buffer to screen
 *
 */

void futer_window_recalc(void *p) {
    futer_surface_t *surfacep;
    futer_window *windowp;

    _p_to_surfacep;
    _p_to_windowp;

    C();

    for (int i = 0; i < surfacep->nsubs; i++) {
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_HITBOX)
            futer_window_update_hitbox(windowp, surfacep->subs[i]);
        if (surfacep->subs[i]->traits & FUTER_TRAIT_WANT_FRAME)
            futer_drawable_add_frame(p, surfacep->subs[i]);
    }
}


/**
 * draw a subdrawable's frontbuf on window's frontbuf.
 * @param void *p the surface (window)
 * @param void *s the subdrawable to draw
 *
 * uses subdrawable's effective coordinates to figure out where to
 * draw it. this can be safely called by the threads running the event
 * handlers of drawables, as each of them will be drawing on their own
 * area. TODO: solve purposefully overlapping drawables' case.
 */
void futer_window_draw_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_window *windowp;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    windowp = (futer_window *) surfacep;

    futer_surface_clear_sub_rect(surfacep, subp);

    futer_copy_area(surfacep->frontbuf, subp->frontbuf, subp->position,
                    futer->zero_position, subp->size, 1, 0);

    xcb_copy_area(futer->screen->xcb_conn, surfacep->frontbuf,
                  windowp->xcb_window, futer->screen->copyarea_gc, 0, 0,
                  0, 0, surfacep->size->width, surfacep->size->height);
}

void futer_window_draw_one(void *p, void *pp) {
    futer_window *fwp;
    futer_drawable_t *drawablep;

    _p_to_fwp;

    C();

    drawablep = (futer_drawable_t *) pp;

    FUCHECK_DRAWABLE(drawablep);

    futer_clear_xcb_drawable(drawablep, fwp->xcb_drawable);

    futer_copy_area(fwp->xcb_drawable, drawablep->xcb_drawable,
                    drawablep->position, futer->zero_position,
                    drawablep->size, 1, 0);

    xcb_copy_area(futer->screen->xcb_conn, fwp->xcb_drawable,
                  fwp->xcb_window, futer->screen->copyarea_gc, 0, 0, 0,
                  0, fwp->size->width, fwp->size->height);
}

/**
 * draw window frontbuf to xcb_window.
 * @param void *p the window
 *
 * checks for FUTER_W_MAPPED and the existence of frontbuf
 */
void futer_window_draw(void *p) {
    futer_window *fwp;

    _p_to_fwp;

    C();

    if (!(fwp->wstate & FUTER_W_MAPPED)) {
        debugprintf(D_X "won't draw window before it is mapped\n");
        return;
    }

    if (!fwp->xcb_window) {
        debugprintf(D_WTF "no xcb window?\n");
        return;
    }
    if (!fwp->frontbuf /* && !fwp->_drawinfo->xcb_drawable */) {
        debugprintf(D_WTF "no frontbuf?\n");
        return;
    }
    /**
     * move window's own drawinfo code here for frames, possible
     * printed text etc. all that is drawn on top of the frontbuf
     * where all the subdrawables already are.
     */

    futer_draw_one_on_xcb_drawable((futer_drawable_t *) fwp,
                                   fwp->frontbuf, futer->zero_position);

    /**
     * note to self: draw to window, not to drawable.
     */
    xcb_copy_area(futer->screen->xcb_conn,
                  /* fwp->xcb_drawable, */ fwp->frontbuf,
                  fwp->xcb_window, futer->screen->copyarea_gc, 0, 0, 0,
                  0, fwp->size->width, fwp->size->height);
}

void futer_window_refresh(void *p) {
    futer_window *fwp;
#ifdef FUTER_DEBUG_PERFORMANCE
    uint64_t time_spent, t_start, drawn;
    char *me;
#endif

    _p_to_fwp;

    fwp->react(fwp);

    return;

#if 0
    if (!(fwp->wstate & FUTER_W_MAPPED))
        return;
#endif

#ifdef FUTER_DEBUG_PERFORMANCE
    drawn   = 0;
    t_start = micros();
#endif

    for (int i = 0; i < fwp->nchildren; i++)
        if (fwp->children[i]->state->draw & FUTER_S_MUST_REDRAW)
            /* futer_window_draw_one(fwp, fwp->children[i]);*/
            fwp->state->draw |= FUTER_S_MUST_REDRAW;

    if (fwp->state->draw & FUTER_S_RESIZED
        || fwp->state->draw & FUTER_S_MUST_RECALC)
        fwp->recalc(fwp);

    if (fwp->state->draw & FUTER_S_MUST_REDRAW) {
        for (int i = 0; i < fwp->nchildren; i++) {
            fwp->children[i]->refresh(fwp->children[i]);
            fwp->children[i]->redraw(fwp->children[i]);
#ifdef FUTER_DEBUG_PERFORMANCE
            drawn++;
#endif
        }

        futer_clear_xcb_drawable_by_size(
            fwp->size, fwp->_drawinfo->xcb_drawable,
            futer_gimme_pen(FUTER_COLPURP_BG, fwp)[1]);
        futer_clear_xcb_drawable_by_size(
            fwp->size, fwp->xcb_drawable,
            futer_gimme_pen(FUTER_COLPURP_BG, fwp)[1]);

        for (int i = 0; i < fwp->nchildren; i++) {
            futer_copy_area(
                fwp->xcb_drawable, fwp->children[i]->xcb_drawable,
                fwp->children[i]->position, futer->zero_position,
                fwp->children[i]->size, 1, 0);
        }

        futer_draw_one_on_xcb_drawable((futer_drawable_t *) fwp,
                                       fwp->xcb_drawable,
                                       futer->zero_position);

        futer_window_draw(fwp);
    }


#ifdef FUTER_DEBUG_PERFORMANCE
    time_spent = micros() - t_start;

    me         = FUPRINT(fwp);
    if (drawn)
        debugprintf(D_PROF
                    "%s: drew %ld drawables in %ld.%06ld seconds\n",
                    me, drawn, time_spent / (uint64_t) 1000000,
                    (time_spent % 1000000));
    free(me);
#endif
}

static inline int in_hitbox(futer_position_t *pp, futer_hitbox *fhbp) {
    return (pp->x > fhbp->position->eff_x
            && pp->x < fhbp->position->eff_x + fhbp->size->width)
           && (pp->y > fhbp->position->eff_y
               && pp->y < fhbp->position->eff_y + fhbp->size->height);
}

void futer_window_process_event(void *p, futer_event *fep) {
    futer_drawable_t *prevp, *targetp;
    futer_window *fwp;
    futer_event *nfep;

    _p_to_fwp;

    targetp = (futer_drawable_t *) fep->target;

    switch (fep->type) {
    case FUTER_E_EXPOSED:
    case FUTER_E_REFRESH_REQUEST:
    case FUTER_E_REDRAW_REQUEST:
        if (targetp != (futer_drawable_t *) fwp)
            targetp->react(targetp);
        fwp->state->draw |= FUTER_S_MUST_REDRAW;
        break;
    case FUTER_E_BUTTON_PRESS:
        for (int i = 0; i < fwp->nhitboxes; i++) {
            if (fwp->hitboxes[i]->owner->state->visibility
                    == FUTER_V_VISIBLE
                && in_hitbox(fep->position, fwp->hitboxes[i])) {

                if (fep->code == 1)
                    futer_set_focused(fwp->hitboxes[i]->owner);
                if (fep->code < 4)
                    futer_set_pressed(fwp->hitboxes[i]->owner);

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
            if (prevp && prevp->process_event) {
                nfep         = futer_event_copy(fep);
                nfep->target = prevp;

                futer_event_add(nfep, fwp);
            }
        }
        break;
    case FUTER_E_RESIZED:
        FUCHECK(fep->data, FUTYPE_SIZE);
        fwp->set_size(fwp, (futer_size_t *) fep->data);
        futer_drawable_setup_back_buffer(fwp);
        futer_drawable_allocate_buffers(fwp);
        fwp->state->draw |= FUTER_S_MUST_RELAYOUT;
        break;
    case FUTER_E_KEYUP:
    case FUTER_E_KEYDOWN:
        break;
    case FUTER_E_MAPPED:
        futer_window_map_callback(fwp, fep);
        break;
    default:
        debugprintf(
            D_MISC
            "got an event but don't know what to do with it so I'll destroy it\n");
    }

    fwp->react(fwp);

    futer_flush();
}

void futer_window_resize(futer_window *fwp) {
    uint32_t values[2];
    FUCHECK(fwp, FUTYPE_WINDOW);

    values[0] = fwp->size->width;
    values[1] = fwp->size->height;

    xcb_configure_window(
        futer->screen->xcb_conn, fwp->xcb_window,
        XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT, values);
}

void futer_window_clear(futer_window *fwp) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    xcb_clear_area(fwp->screen->xcb_conn, 0, fwp->xcb_window, 0, 0,
                   fwp->size->width, fwp->size->height);
}

futer_window *futer_window_add_child(futer_window *fwp, void *p) {
    futer_drawable_t *child;
    FUCHECK(fwp, FUTYPE_WINDOW);
    FUCHECK_DRAWABLE(p);

    child = (futer_drawable_t *) p;

    if (fwp->achildren == fwp->nchildren)
        reallocarray_and_check(fwp->children, (fwp->achildren *= 2),
                               sizeof(futer_drawable_t *));

    futer_drawable_check(child);

    fwp->children[fwp->nchildren] = child;
    child->surface                = (futer_drawable_t *) fwp;

    fwp->nchildren++;
    return fwp;
}

futer_window *futer_window_map(futer_window *fwp) {

    FUCHECK(fwp, FUTYPE_WINDOW);

    if (fwp->state->draw & FUTER_S_MUST_RECALC)
        futer_window_recalc((futer_drawable_t *) fwp);

    if (!(fwp->size->width))
        fwp->state->error |= FUTER_S_SIZE_MISSING;
    if (!(fwp->size->height))
        fwp->state->error |= FUTER_S_SIZE_MISSING;
    if (!(fwp->style))
        fwp->state->error |= FUTER_S_STYLE_MISSING;
    if (!(fwp->position))
        fwp->state->error |= FUTER_S_POSITION_MISSING;

    if (fwp->state->error
        & (FUTER_S_SIZE_MISSING | FUTER_S_STYLE_MISSING
           | FUTER_S_POSITION_MISSING)) {
        debugprintf(D_PLZ "%d\n", fwp->state->error);
        NOPE("need more config");
    }

    if (!(fwp->wstate & FUTER_W_XCB_CREATED))
        futer_window_xcb_create(fwp);

    xcb_map_window(fwp->screen->xcb_conn, fwp->xcb_window);

    futer_flush(); /* in futer_window_map() */

    if (futer->event_system_state != FUTER_EVSYS_READY)
        futer_events_start();

    return fwp;
}

void futer_window_update_hitbox(futer_window *fwp, void *p) {
    futer_position_t *positionp;
    futer_hitbox *hitboxp;
    futer_drawable_t *fdp;

    _p_to_fdp;
    FUCHECK(fwp, FUTYPE_WINDOW);

    if (!fwp->hitboxes)
        calloc_and_check(fwp->hitboxes,
                         (fwp->ahitboxes = FUTER_INITIAL_DRAWABLES),
                         sizeof(futer_hitbox *));

    positionp = futer_position_relative_to(fdp, fwp);
    if (!positionp)
        NOPE("hitbox reqeuest from outside lineage\n");

    hitboxp = futer_window_get_hitbox(fwp, fdp);

    if (!hitboxp) {
        hitboxp = futer_hitbox_new(fdp, 0, positionp, 0);
        if (fwp->nhitboxes == fwp->ahitboxes)
            reallocarray_and_check(fwp->hitboxes, (fwp->ahitboxes *= 2),
                                   sizeof(futer_hitbox *));

        fwp->hitboxes[fwp->nhitboxes] = hitboxp;
        fwp->nhitboxes++;
    } else {
        if (hitboxp->position)
            free(hitboxp->position);
        hitboxp->position = positionp;
    }
}

futer_hitbox *futer_window_get_hitbox(futer_window *fwp,
                                      futer_drawable_t *fdp) {
    for (int i = 0; i < fwp->nhitboxes; i++)
        if (fwp->hitboxes[i]->owner == fdp)
            return fwp->hitboxes[i];
    return NULL;
}

void futer_window_map_callback(void *p, futer_event *fep) {
    futer_window *fwp;

    _p_to_fwp;

    if (fwp->wstate & FUTER_W_NEVER_MAPPED) {
        futer_clear(fwp, fwp->xcb_window);

        if (fwp->first_map_callback)
            fwp->first_map_callback(fwp, fep);
        fwp->wstate &= ~FUTER_W_NEVER_MAPPED;
    }

    fwp->wstate |= FUTER_W_MAPPED;

    if (fwp->map_callback)
        fwp->map_callback(fwp, fep);

    futer_drawable_setup_back_buffer((futer_drawable_t *) fwp);
    futer_drawable_allocate_buffers(fwp);

    fwp->react(fwp);
}

futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title) {
    FUCHECK(fwp, FUTYPE_WINDOW);
    FUCHECK(title, FUTYPE_STRING);

    if (fwp->title)
        futer_string_destroy(fwp->title);

    fwp->title = title;

    xcb_change_property(fwp->screen->xcb_conn, XCB_PROP_MODE_REPLACE,
                        fwp->xcb_window, XCB_ATOM_WM_NAME,
                        XCB_ATOM_STRING, 8, fwp->title->len,
                        fwp->title->bytes);

    return fwp;
}

/* width and height are a ratio, size is two bits from 0=small to 3=huge */
futer_window *futer_window_create_proportional(uint16_t width,
                                               uint16_t height,
                                               uint8_t size) {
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

    if (width > height)
        divisor = width;
    else
        divisor = height;

    effw = ((unit * steppedsize) / FUTER_BASE_SCALE * width / divisor)
           & ~zeromask;
    effh = ((unit * steppedsize) / FUTER_BASE_SCALE * height / divisor)
           & ~zeromask;

    return futer_window_create(futer_size_new(effw, effh),
                               futer->zero_position);
}

futer_window *futer_window_create(futer_size_t *fszp,
                                  futer_position_t *fpp) {
    futer_window *fwp;

    calloc_and_check(fwp, 1, sizeof(futer_window));

    OF_FUTYPE(fwp, FUTYPE_WINDOW);


    futer_drawable_init(fwp, futer_window_refresh, futer_window_recalc,
                        futer_window_draw);

    futer_surface_init(fwp);

    fwp->process_event = futer_window_process_event;

    calloc_and_check(fwp->children, FUTER_INITIAL_CHILDREN,
                     sizeof(futer_generic *));

    fwp->achildren   = FUTER_INITIAL_CHILDREN;

    fwp->style       = futer->prog->style;
    fwp->screen      = futer->screen;

    fwp->surface     = (futer_drawable_t *) fwp;

    fwp->wstate      = FUTER_W_INITIALIZED | FUTER_W_NEVER_MAPPED;
    fwp->state->draw = FUTER_S_MUST_RELAYOUT | FUTER_S_MUST_RECALC
                       | FUTER_S_MUST_REDRAW;

    fwp->traits = FUTER_TRAIT_SURFACE | FUTER_TRAIT_WANT_BACKBUF;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        fwp->set_size((futer_drawable_t *) fwp, fszp);
    }

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        fwp->set_position((futer_drawable_t *) fwp, fpp);
    }

    futer_add_window(fwp);

    futer_window_xcb_create(fwp);

    return fwp;
}
