#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "font.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"

void futer_drawable_init(void *p, FUTER_DRAWABLE_REFRESH_F,
                         FUTER_DRAWABLE_RECALC_F,
                         FUTER_DRAWABLE_REDRAW_F) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    fdp->state             = futer_state_new();

    fdp->_drawinfo         = futer_drawinfo_new(0);

    fdp->style             = futer_get_default_style();
    fdp->state->draw       = FUTER_S_MUST_RECALC | FUTER_S_RESIZED;
    fdp->state->visibility = FUTER_V_VISIBLE;

    fdp->scale             = FUTER_BASE_SCALE;

    if (refresh != NULL)
        fdp->refresh = refresh;
    if (recalc != NULL)
        fdp->recalc = recalc;
    if (redraw != NULL)
        fdp->redraw = redraw;

    fdp->set_size      = futer_drawable_set_size;
    fdp->set_position  = futer_drawable_set_position;
    fdp->set_placement = futer_drawable_set_placement;
    fdp->set_style     = futer_drawable_set_style;
    if (fdp->traits & FUTER_TRAIT_WANT_HITBOX)
        fdp->process_event = futer_drawable_process_event;
}

void futer_drawable_refresh(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (fdp->state->error) {
        char *estr;
        estr = FUPRINT(fdp);
        dprintf(D_WTF "%s in error state", estr);
        free(estr);
        return;
    }

    if (fdp->state->draw & FUTER_S_MUST_RECALC)
        fdp->recalc(p);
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
        dprintf(D_WTF "%s: _drawinfo buf %dx%d\n", t, fdp->size->width,
                fdp->size->height);
        free(t);
#endif
    }

    if (fdp->xcb_drawable)
        xcb_free_pixmap(futer->screen->xcb_conn, fdp->xcb_drawable);

    fdp->xcb_drawable = futer_get_xcb_id(p, FUTER_XI_DRAWABLE);

#ifdef FUTER_DEBUG_BACK_BUFFER_ALLOC
    t = FUPRINT(fdp);
    dprintf(D_WTF "%s:      main buf %dx%d\n", t, fdp->size->width,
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

    /* TODO: implementation, probably in actual objects */
    _wtf_drawable((futer_drawable_t *) surfacep,
                  "called this method for no reason\n");
    _wtf_drawable(subp, "and this one is not any better\n");
}

void futer_drawable_back_to_front(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (!fdp->frontbuf || !fdp->backbuf) {
        char *fdpstr = FUPR(fdp);
        dprintf(D_WTF "%s called back_to_front but is missing either\n",
                fdpstr);
        free(fdpstr);
    }

    futer_copy_area(fdp->frontbuf, fdp->backbuf, futer->zero_position,
                    futer->zero_position, fdp->size, 0, 0);
}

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

    if (fdp->traits & FUTER_TRAIT_USES_BACKBUF)
        futer_drawable_back_to_front(fdp);
    else
        futer_draw_one_on_xcb_drawable(fdp, fdp->xcb_drawable,
                                       futer->zero_position);
    fdp->state->draw = FUTER_S_REDRAWN;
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
    futer_drawable_t *fdp;
    char *strp, *strp2;

    _p_to_fdp;

    switch (fep->type) {
    case FUTER_E_BUTTON_PRESS:
        if (fdp->click)
            fdp->click(fdp, fep);
    case FUTER_E_BUTTON_RELEASE:
        fdp->refresh(fdp);
        break;
    case FUTER_E_KEYUP:
        if (fdp->keyup)
            fdp->keyup(fdp, fep);
        break;
    case FUTER_E_KEYDOWN:
        if (fdp->keydown)
            fdp->keydown(fdp, fep);
        break;
    default:
#ifdef FUTER_DEBUG_EVENTS
        strp  = FUPRINT(fep);
        strp2 = FUPRINT(fdp);
        dprintf(D_EV "%s received %s\n", strp2, strp);
        free(strp);
        free(strp2);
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
    dprintf(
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

    plp->pen = &_DEFAULT_OOH_GC;

    /* lower left -> upper left -> upper right */
    futer_polyline_add_point(plp, corr_x, corr_y + corr_h);
    futer_polyline_add_point(plp, corr_x, corr_y);
    futer_polyline_add_point(plp, corr_x + corr_w, corr_y);

    futer_drawinfo_add_primitive(surfacep->_drawinfo, plp);

    plp      = futer_polyline_new(3);

    plp->pen = &_DEFAULT_WOW_GC;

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
