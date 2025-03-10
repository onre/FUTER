#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "font.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"

void futer_drawable_init(void *p, void (*refresh)(void *),
                         void (*recalc)(void *),
                         void (*redraw)(void *)) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    drawablep->state             = futer_state_new();

    drawablep->_drawinfo         = futer_drawinfo_new(0);

    drawablep->style             = futer_get_default_style();
    drawablep->state->draw       = FUTER_S_MUST_RECALC;

    drawablep->state->visibility = FUTER_V_VISIBLE;

    drawablep->scale             = FUTER_BASE_SCALE;

    if (refresh != NULL)
        drawablep->refresh = refresh;
    if (recalc != NULL)
        drawablep->recalc = recalc;
    if (redraw != NULL)
        drawablep->redraw = redraw;
    /* TODO: make arg */
    drawablep->update        = futer_drawable_update;

    drawablep->react         = futer_drawable_react;

    drawablep->set_size      = futer_drawable_set_size;
    drawablep->set_position  = futer_drawable_set_position;
    drawablep->set_placement = futer_drawable_set_placement;
    drawablep->set_style     = futer_drawable_set_style;
    if (drawablep->traits & FUTER_TRAIT_WANT_HITBOX)
        drawablep->process_event = futer_drawable_process_event;

    drawablep->state->draw =
        FUTER_S_MUST_RECALC | FUTER_S_MUST_REDRAW | FUTER_S_MUST_UPDATE;
}

void futer_drawable_react(void *p) {
    futer_drawable_t *drawablep;
    futer_surface_t *surfacep;
    char *surfacestr, *drawablestr;

    _p_to_drawablep;
    _p_to_surfacep;

    surfacestr  = FUPRINT(surfacep);
    drawablestr = FUPRINT(drawablep);

    if (drawablep->state->error) {
        debugprintf(D_ANGSTA "%s in error state\n", drawablestr);
        goto out;
    }

#ifdef FUTER_DEBUG_REACTIONS
    debugprintf(D_MISC D_LTBLUE "provoked" D_NC ": ");
    FUPRINL(drawablep);
#endif

    if (drawablep->state->draw & FUTER_S_MUST_RELAYOUT
        && drawablep->traits & FUTER_TRAIT_SURFACE) {
        if (surfacep->relayout) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_CYAN "reaction" D_NC
                                      ": relayout() for ");
            FUPRINL(drawablep);
#endif
            surfacep->relayout(surfacep);
            drawablep->state->draw &= ~FUTER_S_MUST_RELAYOUT;
            drawablep->state->draw |= FUTER_S_RESIZED;
        } else
            debugprintf(D_WTF "%s has no relayout()\n", surfacestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_RECALC) {
        if (drawablep->recalc) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_PINK "reaction" D_NC
                                      ": recalc() for ");
            FUPRINL(drawablep);
#endif
            drawablep->recalc(drawablep);
            drawablep->state->draw &= ~FUTER_S_MUST_RECALC;
            drawablep->state->draw &= ~FUTER_S_RESIZED;
            drawablep->state->draw |= FUTER_S_MUST_REDRAW;
        } else
            debugprintf(D_WTF "%s has no recalc()\n", drawablestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_REDRAW) {
        if (drawablep->redraw) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_YELLOW "reaction" D_NC
                                        ": redraw() for ");
            FUPRINL(drawablep);
#endif
            futer_drawable_draw(drawablep);
            drawablep->state->draw &= ~FUTER_S_MUST_REDRAW;
            drawablep->state->draw |=
                FUTER_S_REDRAWN | FUTER_S_MUST_UPDATE;

            if (drawablep->surface != drawablep)
                futer_drawable_provoke(drawablep->surface);
        } else
            debugprintf(D_WTF "%s has no redraw()\n", drawablestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_UPDATE) {
        if (drawablep->update) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_LTGREEN "reaction" D_NC
                                         ": update() for ");
            FUPRINL(drawablep);
#endif
            drawablep->update(drawablep);
            drawablep->state->draw &= ~FUTER_S_MUST_UPDATE;
        } else
            debugprintf(D_WTF "%s has no update()\n", drawablestr);
    }

out:
    free(surfacestr);
    free(drawablestr);
}

void futer_drawable_update(void *p) {
    futer_drawable_t *drawablep;
    futer_surface_t *surfacep;

    _p_to_drawablep;
    _p_to_surfacep;

    C();

    if (drawablep->traits & FUTER_TRAIT_SURFACE)
        futer_surface_update(p);
}

void futer_drawable_refresh(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (fdp->state->error) {
        char *estr;
        estr = FUPRINT(fdp);
        debugprintf(D_WTF "%s in error state", estr);
        free(estr);
        return;
    }
}

void futer_drawable_set_position(void *p, futer_position_t *positionp) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK(positionp, FUTYPE_POSITION);

    fdp->position = positionp;
}

void futer_drawable_set_placement(void *p,
                                  futer_placement_t *placementp) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK(placementp, FUTYPE_PLACEMENT);

    fdp->placement = placementp;
}

void futer_drawable_set_size(void *p, futer_size_t *sizep) {
    uint16_t owidth, oheight;
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK(sizep, FUTYPE_SIZE);

    owidth  = 0;
    oheight = 0;

    if (fdp->size) {
        owidth  = fdp->size->width;
        oheight = fdp->size->height;
    }

    fdp->size = sizep;

    if (fdp->size->width != owidth || fdp->size->height != oheight)
        futer_drawable_resized(fdp);
}

void futer_drawable_resized(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    fdp->state->draw |= FUTER_S_RESIZED;
}

void futer_drawable_resize_to(void *p, uint16_t width,
                              uint16_t height) {
    futer_drawable_t *fdp;
    int changed;

    _p_to_fdp;

    changed = 1;

    if (!fdp->size)
        fdp->size = futer_size_new(width, height);
    else if (width == fdp->size->width && height == fdp->size->height)
        changed = 0;

    if (changed)
        futer_drawable_resized(fdp);
}

xcb_drawable_t futer_drawable_create_mask(void *p, uint16_t width,
                                          uint16_t height) {
    xcb_drawable_t drawable;
    futer_size_t *sizep;
    futer_drawable_t *fdp;
    xcb_gcontext_t maskpen;
    uint32_t mask;
    uint32_t values[4];

    _p_to_fdp;

    drawable = futer_get_xcb_id(fdp, FUTER_XI_PIXMAP);

    xcb_create_pixmap(futer->screen->xcb_conn, 1, drawable,
                      futer->screen->xcb_screen->root, width, height);

    maskpen   = xcb_generate_id(futer->screen->xcb_conn);

    /* bg 1 fg 0 -> jotain tapahtuu ... tää kai täyttää maskin siis ykkösillä ja jep*/
    mask      = XCB_GC_FOREGROUND | XCB_GC_GRAPHICS_EXPOSURES;
    values[0] = 0;
    values[1] = 0;

    xcb_create_gc(futer->screen->xcb_conn, maskpen, drawable, mask,
                  values);

    sizep = futer_size_new(width, height);

    futer_clear_xcb_drawable_by_size(sizep, drawable, maskpen);

    futer_check_xcb_error();

    return drawable;
}

xcb_drawable_t futer_drawable_create_scratchpad(void *p, uint16_t width,
                                                uint16_t height) {
    xcb_drawable_t drawable;
    futer_size_t *sizep;
    futer_drawable_t *fdp;

    _p_to_fdp;

    drawable = futer_get_xcb_id(fdp, FUTER_XI_PIXMAP);

    xcb_create_pixmap(futer->screen->xcb_conn,
                      futer->screen->root_depth, drawable,
                      futer->screen->xcb_screen->root, width, height);

    sizep = futer_size_new(width, height);

    futer_clear_xcb_drawable_by_size(
        sizep, drawable, futer_gimme_pen(FUTER_COLPURP_BG, fdp)[1]);

    free(sizep);

    return drawable;
}

void futer_drawable_destroy_scratchpad(xcb_drawable_t scratchpad) {
    xcb_free_pixmap(futer->screen->xcb_conn, scratchpad);
}

void futer_drawable_allocate_buffers(void *p) {
    futer_drawable_t *drawablep;
#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    char *t;
#endif

    _p_to_drawablep;

    if (drawablep->frontbuf)
        futer_destroy_pixmap(drawablep->frontbuf);
    if (drawablep->backbuf)
        futer_destroy_pixmap(drawablep->backbuf);

    drawablep->frontbuf =
        futer_get_xcb_id(p, FUTER_XI_DRAWINFO_DRAWABLE);

    xcb_create_pixmap(futer->screen->xcb_conn,
                      futer->screen->root_depth, drawablep->frontbuf,
                      futer->screen->xcb_screen->root,
                      drawablep->size->width, drawablep->size->height);

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    t = FUPR(drawablep);
    debugprintf(D_MISC "%s frontbuf XCB ID: %d\n", t,
                drawablep->frontbuf);
#endif

    futer_clear_xcb_drawable_by_size(
        drawablep->size, drawablep->frontbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);

    if (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF) {
        drawablep->backbuf =
            futer_get_xcb_id(p, FUTER_XI_DRAWINFO_DRAWABLE);

        xcb_create_pixmap(
            futer->screen->xcb_conn, futer->screen->root_depth,
            drawablep->backbuf, futer->screen->xcb_screen->root,
            drawablep->size->width, drawablep->size->height);

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
        debugprintf(D_MISC "%s backbuf XCB ID: %d\n", t,
                    drawablep->backbuf);
#endif

        futer_clear_xcb_drawable_by_size(
            drawablep->size, drawablep->backbuf,
            futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);
    }
    futer_flush();

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    free(t);
#endif
}


void futer_drawable_setup_back_buffer(void *p) {
    futer_drawable_t *fdp;
#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    char *t;
#endif

    _p_to_fdp;

    if (fdp->state->visibility != FUTER_V_VISIBLE)
        return;

    if (!(fdp->_drawinfo->flags & FUTER_DRAWINFO_NO_BACK_BUFFER)) {
        if (fdp->_drawinfo->xcb_drawable)
            xcb_free_pixmap(futer->screen->xcb_conn,
                            fdp->_drawinfo->xcb_drawable);

        fdp->_drawinfo->xcb_drawable =
            futer_get_xcb_id(p, FUTER_XI_DRAWINFO_DRAWABLE);

        xcb_create_pixmap(futer->screen->xcb_conn,
                          futer->screen->root_depth,
                          fdp->_drawinfo->xcb_drawable,
                          futer->screen->xcb_screen->root,
                          fdp->size->width, fdp->size->height);

        futer_clear_xcb_drawable_by_size(
            fdp->size, fdp->_drawinfo->xcb_drawable,
            futer_gimme_pen(FUTER_COLPURP_BG, fdp)[1]);

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
        t = FUPRINT(fdp);
        debugprintf(D_WTF "%s: _drawinfo buf %dx%d\n", t,
                    fdp->size->width, fdp->size->height);
        free(t);
#endif
    }

    if (fdp->xcb_drawable)
        xcb_free_pixmap(futer->screen->xcb_conn, fdp->xcb_drawable);

    fdp->xcb_drawable = futer_get_xcb_id(p, FUTER_XI_DRAWABLE);

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    t = FUPRINT(fdp);
    debugprintf(D_WTF "%s:      main buf %dx%d\n", t, fdp->size->width,
                fdp->size->height);
    free(t);
#endif
    xcb_create_pixmap(futer->screen->xcb_conn,
                      futer->screen->root_depth, fdp->xcb_drawable,
                      futer->screen->xcb_screen->root, fdp->size->width,
                      fdp->size->height);
}

void futer_drawable_set_style(void *p, futer_style *fstp) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (!fstp)
        fstp = futer_get_default_style();
    else
        FUCHECK(fstp, FUTYPE_STYLE);

    if (fdp->style == futer_get_default_style())
        fdp->style = futer_style_new(fstp);
    else
        futer_style_copy_values(fdp->style, fstp);
}

void futer_drawable_check(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (fdp->position)
        fdp->state->error &= ~FUTER_S_POSITION_MISSING;
    else
        fdp->state->error |= FUTER_S_POSITION_MISSING;

    if (fdp->placement)
        fdp->state->error &= ~FUTER_S_PLACEMENT_MISSING;
    else
        fdp->state->error |= FUTER_S_PLACEMENT_MISSING;

    if (fdp->size)
        fdp->state->error &= ~FUTER_S_SIZE_MISSING;
    else
        fdp->state->error |= FUTER_S_SIZE_MISSING;

    if (fdp->style)
        fdp->state->error &= ~FUTER_S_STYLE_MISSING;
    else
        fdp->state->error |= FUTER_S_STYLE_MISSING;
}

void futer_drawable_provoke(void *p) {
    futer_drawable_t *drawablep;
    futer_event *fep;

    _p_to_drawablep;

    fep         = futer_event_new(FUTER_E_PROVOCATION);
    fep->target = drawablep;
    futer_event_add(fep, p);
}

void futer_drawable_request_refresh(void *p) {
    futer_drawable_t *fdp;
    futer_event *fep;

    _p_to_fdp;

    FYI("*** LEGACY ***\n");

    fdp->state->draw |= FUTER_S_MUST_RECALC;

    fep         = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->target = fdp->surface;
    futer_event_add(fep, p);
}

void futer_drawable_request_redraw(void *p) {
    futer_drawable_t *fdp;
    futer_event *fep;

    _p_to_fdp;

    FYI("*** LEGACY ***\n");

    fdp->state->draw |= FUTER_S_MUST_REDRAW;

    fep         = futer_event_new(FUTER_E_REDRAW_REQUEST);
    fep->target = fdp->surface;
    futer_event_add(fep, p);
}

/* draw subdrawable s on surface p. */
void futer_drawable_draw_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

    C();

    futer_surface_clear_sub_rect(surfacep, subp);
    futer_surface_copy_sub(surfacep, subp);

    /* TODO: pester surface about redrawing itself? */
}

void futer_drawable_back_to_front(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (!fdp->frontbuf || !fdp->backbuf) {
        char *fdpstr = FUPR(fdp);
        debugprintf(D_WTF
                    "%s called back_to_front but is missing either\n",
                    fdpstr);
        free(fdpstr);
    }

    futer_copy_area(fdp->frontbuf, fdp->backbuf, futer->zero_position,
                    futer->zero_position, fdp->size, 0, 0);
}

void futer_drawable_draw(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    C();

    if (drawablep->state->visibility != FUTER_V_VISIBLE)
        return;

    if (!drawablep->frontbuf
        || (!drawablep->backbuf
            && (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF)))
        futer_drawable_allocate_buffers(drawablep);

    if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_CLEAR)
        futer_clear_xcb_drawable_by_size(
            drawablep->size,
            (drawablep->traits & FUTER_DRAWINFO_USE_BACKBUF)
                ? drawablep->backbuf
                : drawablep->frontbuf,
            futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);

    /**
     * here the drawable's draw function is called and it does whatever
     * is necessary. first we check for a terrible footgun.
     *
     * for example, in case of button this chooses the right buffer to copy over.
     */
    if (drawablep->redraw != futer_drawable_draw)
        drawablep->redraw(drawablep);

    /**
     * at this point there is no excuse for not having one.
     */
    if (!drawablep->_drawinfo)
        _wtf_drawable(drawablep, "can't draw, no drawinfo\n");

    futer_draw_one_on_xcb_drawable(
        drawablep,
        (drawablep->traits & FUTER_DRAWINFO_USE_BACKBUF)
            ? drawablep->backbuf
            : drawablep->frontbuf,
        futer->zero_position);
}

void futer_drawable_set_font(futer_drawable_t *fdp,
                             futer_font_hershey_t *font) {
    FUCHECK_DRAWABLE(fdp);
    FUCHECK(fdp->style, FUTYPE_STYLE);

    if (!font)
        NOPE("NULL font");

    fdp->style->font = font;
    futer_style_calculate_em16ths(fdp->style, fdp->scale);
}

/* calls event handlers such as click et al */
void futer_drawable_process_event(void *p, futer_event *fep) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    switch (fep->type) {
    case FUTER_E_BUTTON_PRESS:
        if (drawablep->click)
            drawablep->click(drawablep, fep);
        break;
    case FUTER_E_BUTTON_RELEASE:
        if (drawablep->unclick)
            drawablep->unclick(drawablep, fep);
        break;
    case FUTER_E_KEYUP:
        if (drawablep->keyup)
            drawablep->keyup(drawablep, fep);
        break;
    case FUTER_E_KEYDOWN:
        if (drawablep->keydown)
            drawablep->keydown(drawablep, fep);
        break;
    case FUTER_E_PROVOCATION:
        break;
    default:
#ifdef FUTER_DEBUG_EVENTS
        {
            char *eventstrp, *drawablestrp;
            eventstrp    = FUPRINT(fep);
            drawablestrp = FUPRINT(drawablep);
            debugprintf(D_EV "%s received %s\n", drawablestrp,
                        eventstrp);
            free(eventstrp);
            free(drawablestrp);
        }
#endif
        break;
    }
    drawablep->react(drawablep);
    futer_event_destroy(fep);
}

void futer_drawable_add_frame(void *sp, void *p) {
    futer_polyline *plp;
    futer_drawable_t *surfacep;
    futer_drawable_t *fdp;

    int16_t corr_x, corr_y, corr_w, corr_h, corr;

    _p_to_fdp;

    FUCHECK_DRAWABLE(sp);
    surfacep = (futer_drawable_t *) sp;

#ifdef FUTER_DEBUG_DRAWING
    debugprintf(
        D_HMM
        "drawing frame; drawable margin %d px, surface padding %d px\n",
        EM16IFY(fdp->style, margin), EM16IFY(surfacep->style, padding));
#endif

    corr     = EM16IFY(surfacep->style, padding) / 2;

    corr_x   = fdp->position->eff_x - corr;
    corr_y   = fdp->position->eff_y - corr;
    corr_w   = fdp->size->width + corr + corr;
    corr_h   = fdp->size->height + corr + corr;

    plp      = futer_polyline_new(3);

    plp->pen = &futer_gimme_pen(FUTER_COLPURP_TOPLEFT, fdp)[0];

    /* lower left -> upper left -> upper right */
    futer_polyline_add_point(plp, corr_x, corr_y + corr_h);
    futer_polyline_add_point(plp, corr_x, corr_y);
    futer_polyline_add_point(plp, corr_x + corr_w, corr_y);

    futer_drawinfo_add_primitive(surfacep->_drawinfo, plp);

    plp      = futer_polyline_new(3);

    plp->pen = &futer_gimme_pen(FUTER_COLPURP_BOTTOMRIGHT, fdp)[0];

    futer_polyline_add_point(plp, corr_x + corr_w, corr_y);
    futer_polyline_add_point(plp, corr_x + corr_w, corr_y + corr_h);
    futer_polyline_add_point(plp, corr_x, corr_y + corr_h);

    futer_drawinfo_add_primitive(surfacep->_drawinfo, plp);
}


futer_extents *futer_drawable_print(void *p, int16_t x, int16_t y,
                                    futer_scale_factor scale,
                                    futer_string *fsp) {
    futer_drawable_t *fdp;
    futer_extents *fexp;

    _p_to_fdp;

    FUCHECK(fsp, FUTYPE_STRING);

    fexp = futer_render_text_get_real_extents(fsp, fdp->style->font,
                                              scale);

    futer_drawinfo_add_primitives(
        fdp->_drawinfo,
        futer_render_text(fsp, fdp->style->font,
                          &futer_gimme_pen(FUTER_COLPURP_FG, fdp)[1],
                          scale, x, y));

    return fexp;
}

futer_extents *futer_drawable_asprintf(void *p, int16_t x, int16_t y,
                                       futer_scale_factor scale,
                                       const char *fmt, ...) {
    futer_string *fsp;
    va_list va;
    char *tp;

    tp = NULL;

    va_start(va, fmt);
    vasprintf(&tp, fmt, va);
    va_end(va);

    fsp = futer_string_new(tp);

    free(tp);

    return futer_drawable_print(p, x, y, scale, fsp);
}
