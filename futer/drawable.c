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

    drawablep->set_size      = futer_drawable_set_size;
    drawablep->set_position  = futer_drawable_set_position;
    drawablep->set_placement = futer_drawable_set_placement;
    drawablep->set_style     = futer_drawable_set_style;
    if (drawablep->traits & FUTER_TRAIT_WANT_HITBOX)
        drawablep->process_event = futer_drawable_process_event;
}

void futer_drawable_update(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    _wtf_drawable(
        drawablep,
        "default update function called, redirecting to refresh()\n");
    drawablep->refresh(p);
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

    if (fdp->state->draw & FUTER_S_MUST_RECALC)
        fdp->recalc(p);
    if (fdp->state->draw & FUTER_S_MUST_REDRAW)
        fdp->redraw(p);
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

    _p_to_drawablep;

    if (drawablep->frontbuf)
        futer_destroy_pixmap(drawablep->frontbuf);
    if (drawablep->backbuf)
        futer_destroy_pixmap(drawablep->backbuf);

    drawablep->frontbuf =
        futer_get_xcb_id(p, FUTER_XI_DRAWINFO_DRAWABLE);

    xcb_create_pixmap(futer->screen->xcb_conn, XCB_COPY_FROM_PARENT,
                      drawablep->frontbuf,
                      futer->screen->xcb_screen->root,
                      drawablep->size->width, drawablep->size->height);

    futer_clear_xcb_drawable_by_size(
        drawablep->size, drawablep->frontbuf,
        futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);

    if (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF) {
        drawablep->backbuf =
            futer_get_xcb_id(p, FUTER_XI_DRAWINFO_DRAWABLE);

        xcb_create_pixmap(
            futer->screen->xcb_conn, XCB_COPY_FROM_PARENT,
            drawablep->backbuf, futer->screen->xcb_screen->root,
            drawablep->size->width, drawablep->size->height);

        futer_clear_xcb_drawable_by_size(
            drawablep->size, drawablep->backbuf,
            futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);
    }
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

#if 0
    fdp->state->draw = FUTER_S_NEED_RECALC;

    fep              = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->target      = (futer_drawable *) fdp;
    futer_event_add(fep, p);
#endif
}

#if 0
void futer_drawable_set_pen(void *p, uint8_t index,
                            xcb_gcontext_t *pen) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (!pen)
        NOPE("that's not a pen");
    if (!*pen)
        NOPE("that looks like a pen but has no ink");
    if (index > 0xf)
        NOPE("only got 0x10 pockets");

    fdp->pens[index] = *pen;
}
#endif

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

void futer_drawable_request_refresh(void *p) {
    futer_drawable_t *fdp;
    futer_event *fep;

    _p_to_fdp;

    fdp->state->draw |= FUTER_S_MUST_RECALC;

    fep         = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->target = fdp->surface;
    futer_event_add(fep, p);
}

void futer_drawable_request_redraw(void *p) {
    futer_drawable_t *fdp;
    futer_event *fep;

    _p_to_fdp;

    fdp->state->draw |= FUTER_S_MUST_REDRAW;

    fep         = futer_event_new(FUTER_E_REDRAW_REQUEST);
    fep->target = fdp->surface;
    futer_event_add(fep, p);
}

void futer_drawable_draw_sub(void *p, void *s) {
    futer_surface_t *surfacep;
    futer_drawable_t *subp;

    _p_to_surfacep;
    _s_to_subp;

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

#if 0
/**
 * causes the drawable to draw itself on its xcb_drawable
 */
void futer_drawable_draw(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (fdp->state->visibility != FUTER_V_VISIBLE)
        return;

    if (!fdp->_drawinfo)
        NOPE("won't draw without _drawinfo");

    if (fdp->state->draw & FUTER_S_RESIZED) {
        futer_drawable_setup_back_buffer(fdp);
        fdp->state->draw &= ~FUTER_S_RESIZED;
    }

    if (!fdp->xcb_drawable || !fdp->_drawinfo->xcb_drawable)
        futer_drawable_setup_back_buffer(fdp);

    if (fdp->state->draw & FUTER_S_MUST_RECALC)
        fdp->recalc(fdp);

    if (fdp->_drawinfo->flags & FUTER_DRAWINFO_CLEAR)
        futer_clear_xcb_drawable_by_size(
            fdp->size, fdp->xcb_drawable,
            futer_gimme_pen(FUTER_COLPURP_BG, fdp)[1]);

    if (fdp->traits & FUTER_TRAIT_WANT_BACKBUF)
        futer_drawable_back_to_front(fdp);
    else
        futer_draw_one_on_xcb_drawable(fdp, fdp->xcb_drawable,
                                       futer->zero_position);
    fdp->state->draw = FUTER_S_REDRAWN;
}
#endif

void futer_drawable_draw(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    if (drawablep->state->visibility != FUTER_V_VISIBLE)
        return;

    if ((drawablep->state->draw & FUTER_S_RESIZED)
        || !drawablep->frontbuf
        || (!drawablep->backbuf
            && (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF))) {
        futer_drawable_allocate_buffers(drawablep);
        drawablep->state->draw &= ~FUTER_S_RESIZED;
    }

    /**
     * recalc is only in drawable.
     */
    if (drawablep->state->draw & FUTER_S_MUST_RECALC)
        drawablep->recalc(drawablep);

    if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_CLEAR)
        futer_clear_xcb_drawable_by_size(
            drawablep->size, drawablep->frontbuf,
            futer_gimme_pen(FUTER_COLPURP_BG, drawablep)[1]);

    /**
     * here the drawable's draw function is called and it does whatever
     * is necessary. first we check for a terrible footgun.
     */
    if (drawablep->redraw != futer_drawable_draw)
        drawablep->redraw(drawablep);
    drawablep->state->draw &= ~FUTER_S_MUST_REDRAW;

    /**
     * at this point there is no excuse for not having one.
     */
    if (!drawablep->_drawinfo)
        _wtf_drawable(drawablep, "can't draw, no drawinfo\n");

    if (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF)
        futer_drawable_back_to_front(drawablep);
    else
        futer_draw_one_on_xcb_drawable(drawablep, drawablep->frontbuf,
                                       futer->zero_position);

    drawablep->state->draw |= FUTER_S_REDRAWN;

    futer_drawable_draw_sub((futer_surface_t *) drawablep->surface,
                            drawablep);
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
                          &_DEFAULT_SMALL_TEXT_GC, scale, x, y));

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
