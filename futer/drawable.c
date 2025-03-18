#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "font.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"
#include "gfxbuf.h"
#include "transmogrify.h"

static void *
futer_drawable_xmog_add(void *p, futer_transmogrifier_args_t *argsp);
static void *
futer_drawable_xmog_del(void *p, futer_transmogrifier_args_t *argsp);
static void *futer_drawable_xmog_run(void *p);

const static futer_drawable_vtable_t _futer_drawable_global_vtable = {
    .set_size      = futer_drawable_set_size,
    .set_style     = futer_drawable_set_style,
    .set_scale     = futer_drawable_set_scale,
    .set_position  = futer_drawable_set_position,
    .set_placement = futer_drawable_set_placement,
    .update        = futer_drawable_update,
    .recalc        = NULL,
    .redraw        = futer_drawable_draw,
    .react         = futer_drawable_react,
    .process_event = futer_drawable_process_event,
    .click         = NULL,
    .unclick       = NULL,
    .keydown       = NULL,
    .keyup         = NULL,
    .resized       = futer_drawable_resized,
    .provoke       = futer_drawable_provoke,
    .get_drawinfo  = futer_drawable_get_drawinfo,
    .xmog_add      = futer_drawable_xmog_add,
    .xmog_del      = futer_drawable_xmog_del,
    .xmog_run      = futer_drawable_xmog_run,
};

static void *
futer_drawable_xmog_add(void *p, futer_transmogrifier_args_t *argsp) {
    futer_drawable_t *drawablep;

    if (!argsp) NOPE("xmog_add argsp == NULL");

    _p_to_drawablep;

    drawablep->xmogp->f->add(drawablep->xmogp, argsp);
    return p;
}

static void *
futer_drawable_xmog_del(void *p, futer_transmogrifier_args_t *argsp) {
    futer_drawable_t *drawablep;

    if (!argsp) NOPE("xmog_del argsp == NULL");

    _p_to_drawablep;

    drawablep->xmogp->f->del(drawablep->xmogp, argsp);
    return p;
}

static void *futer_drawable_xmog_run(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    drawablep->xmogp->f->run(drawablep->xmogp);

    return p;
}

void futer_drawable_init(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    drawablep->style     = futer_get_default_style();

    drawablep->_drawinfo = futer_drawinfo_new(FUTER_INITIAL_DRAWABLES);
    drawablep->_drawinfo->bg =
        (drawablep->traits & FUTER_TRAIT_DISPLAY_TEXT)
            ? futer_gimme_rgb(FUTER_COLPURP_TEXTBG, drawablep)
            : futer_gimme_rgb(FUTER_COLPURP_BG, drawablep);

    drawablep->xmogp = futer_transmogrifier_chain_new(NULL);

    memcpy(
        &drawablep->d,
        &_futer_drawable_global_vtable,
        sizeof(futer_drawable_vtable_t)
    );

    drawablep->scale             = FUTER_BASE_SCALE;

    drawablep->state             = futer_state_new();
    drawablep->state->visibility = FUTER_V_VISIBLE;
    drawablep->state->draw =
        FUTER_S_MUST_RECALC | FUTER_S_MUST_REDRAW | FUTER_S_MUST_UPDATE;
}

/* make p react on its current drawstate.
 * @param void *p the drawable
 */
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

    if (drawablep->traits & FUTER_TRAIT_SURFACE)
        surfacep->s.update(surfacep);

    if (drawablep->state->draw & FUTER_S_MUST_RELAYOUT
        && drawablep->traits & FUTER_TRAIT_SURFACE) {
        if (surfacep->s.relayout) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_CYAN "reaction" D_NC
                                      ": relayout() for ");
            FUPRINL(drawablep);
#endif
            surfacep->s.relayout(surfacep)->s.provoke_recursively(
                surfacep, futer_thread_self()
            );
            drawablep->state->draw &= ~FUTER_S_MUST_RELAYOUT;
            drawablep->state->draw |= FUTER_S_RESIZED;
        } else debugprintf(D_WTF "%s has no relayout()\n", surfacestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_RECALC) {
        if (drawablep->d.recalc) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_PINK "reaction" D_NC ": recalc() for "
            );
            FUPRINL(drawablep);
#endif
            drawablep->d.recalc(drawablep);
            drawablep->state->draw &= ~FUTER_S_MUST_RECALC;
            drawablep->state->draw &= ~FUTER_S_RESIZED;
            drawablep->state->draw |= FUTER_S_MUST_REDRAW;
        } else debugprintf(D_WTF "%s has no recalc()\n", drawablestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_REDRAW) {
        if (drawablep->d.redraw) {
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
                futer_drawable_provoke(drawablep->surface, drawablep);
        } else debugprintf(D_WTF "%s has no redraw()\n", drawablestr);
    }
    if (drawablep->state->draw & FUTER_S_MUST_UPDATE) {
        if (drawablep->d.update) {
#ifdef FUTER_DEBUG_REACTIONS
            debugprintf(D_MISC D_LTGREEN "reaction" D_NC
                                         ": update() for ");
            FUPRINL(drawablep);
#endif
            drawablep->d.update(drawablep);
            drawablep->state->draw &= ~FUTER_S_MUST_UPDATE;
        } else debugprintf(D_WTF "%s has no update()\n", drawablestr);
    }

out:
    free(surfacestr);
    free(drawablestr);
}

void futer_drawable_update(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    if (drawablep->state->draw & FUTER_S_REDRAWN
        && drawablep->surface != drawablep)
        drawablep->d.provoke(drawablep->surface, futer_thread_self());
}

void futer_drawable_set_position(void *p, futer_position_t *positionp) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK(positionp, FUTYPE_POSITION);

    fdp->position = positionp;
}

void futer_drawable_set_placement(
    void *p, futer_placement_t *placementp
) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    FUCHECK(placementp, FUTYPE_PLACEMENT);

    fdp->placement = placementp;
}

void futer_drawable_set_size(void *p, futer_size_t *sizep) {
    uint32_t owidth, oheight;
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

    if (owidth != fdp->size->width || oheight != fdp->size->height)
        fdp->state->draw |= FUTER_S_MUST_RESIZE;
}

void futer_drawable_set_scale(void *p, futer_scale_factor_t scale) {
    futer_drawable_t *drawablep;
    futer_scale_factor_t oldscale;

    _p_to_drawablep;

    FUCHECK_DRAWABLE(drawablep);

    if (!scale) NOPE("0 is not an accepted scale");

    oldscale         = drawablep->scale;
    drawablep->scale = scale;

    if (oldscale != scale) {
        drawablep->state->draw |=
            FUTER_S_MUST_RECALC | FUTER_S_MUST_REDRAW;
        drawablep->d.provoke(drawablep, futer_thread_self());
    }
}

void futer_drawable_set_font(
    futer_drawable_t *fdp, futer_font_hershey_t *font
) {
    FUCHECK_DRAWABLE(fdp);
    FUCHECK(fdp->style, FUTYPE_STYLE);

    if (!font) NOPE("NULL font");

    fdp->style->font = font;
    futer_style_calculate_em16ths(fdp->style, fdp->scale);
}

void futer_drawable_resized(void *p, futer_event_t *fep) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    futer_drawable_allocate_buffers(p);
    if (fdp->traits & FUTER_TRAIT_SURFACE)
        futer_surface_resized(p, fep);

    fdp->state->draw |= FUTER_S_RESIZED;
}

#if 0 /* UNUSED */
void futer_drawable_resize_to(
    void *p, uint32_t width, uint32_t height
) {
    futer_drawable_t *fdp;
    int changed;

    _p_to_fdp;

    changed = 1;

    if (!fdp->size) fdp->size = futer_size_new(width, height);
    else if (width == fdp->size->width && height == fdp->size->height)
        changed = 0;
}
#endif

futer_gfxbuf_t *
futer_drawable_create_mask(void *p, uint16_t width, uint16_t height) {
    futer_gfxbuf_t *gfxbufp;

    gfxbufp = futer_gfxbuf_new(
        p,
        width,
        height,
        FUTER_BPP_1,
        FUTER_GFXBUF_XCB,
        FUTER_GFXBUF_PURPOSE_MASK
    );

    gfxbufp->v->clear(gfxbufp);

    return gfxbufp;
}

/* create an arbitrarily-sized graphics buffer and clear it
 * void *p the drawable
 * uint32_t width width in pixels
 * uint32_t height height in pixels
 * futer_bpp_t depth color depth
 */
futer_gfxbuf_t *futer_drawable_create_scratchpad(
    void *p, uint16_t width, uint16_t height, futer_bpp_t depth
) {
    futer_gfxbuf_t *gfxbufp;

    gfxbufp = futer_gfxbuf_new(
        p,
        width,
        height,
        depth,
        FUTER_GFXBUF_XCB,
        FUTER_GFXBUF_PURPOSE_SCRATCHPAD
    );

    gfxbufp->v->clear(gfxbufp);

    return gfxbufp;
}

void futer_drawable_destroy_scratchpad(xcb_drawable_t scratchpad) {
    xcb_free_pixmap(futer->screen->xcb_conn, scratchpad);
}

/* allocate new front and back for p, destroying old ones if they exist
 * @param void *p the drawable
 */
void futer_drawable_allocate_buffers(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    if (drawablep->front)
        drawablep->front->v->destroy(drawablep->front);
    if (drawablep->back) drawablep->back->v->destroy(drawablep->back);

    drawablep->front = futer_gfxbuf_new(
        drawablep,
        drawablep->size->width,
        drawablep->size->height,
        futer->screen->depth,
        FUTER_GFXBUF_XCB,
        FUTER_GFXBUF_PURPOSE_FRONT
    );

    drawablep->front->v->clear(drawablep->front);

    if (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF) {
        drawablep->back = futer_gfxbuf_new(
            drawablep,
            drawablep->size->width,
            drawablep->size->height,
            futer->screen->depth,
            FUTER_GFXBUF_XCB,
            FUTER_GFXBUF_PURPOSE_BACK
        );

        drawablep->back->v->clear(drawablep->back);
    }

    futer_flush();
}

void futer_drawable_set_style(void *p, futer_style_t *fstp) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    if (!fstp) fstp = futer_get_default_style();
    else FUCHECK(fstp, FUTYPE_STYLE);

    if (drawablep->style == futer_get_default_style())
        drawablep->style = futer_style_new(fstp);
    else futer_style_copy_values(drawablep->style, fstp);
}

/* check drawable's size, style, position and placement and set errorstate accordingly
 * @param void *p the drawable
 */
void futer_drawable_check(void *p) {
    futer_drawable_t *fdp;

    _p_to_fdp;

    if (fdp->position) fdp->state->error &= ~FUTER_S_POSITION_MISSING;
    else fdp->state->error |= FUTER_S_POSITION_MISSING;

    if (fdp->placement) fdp->state->error &= ~FUTER_S_PLACEMENT_MISSING;
    else fdp->state->error |= FUTER_S_PLACEMENT_MISSING;

    if (fdp->size) fdp->state->error &= ~FUTER_S_SIZE_MISSING;
    else fdp->state->error |= FUTER_S_SIZE_MISSING;

    if (fdp->style) fdp->state->error &= ~FUTER_S_STYLE_MISSING;
    else fdp->state->error |= FUTER_S_STYLE_MISSING;
}

/* send a provocation to drawable p.
 * @param void *p the drawable
 */
void futer_drawable_provoke(void *p, void *origin) {
    futer_drawable_t *drawablep;
    futer_event_t *fep;

    _p_to_drawablep;

    fep         = futer_event_new(FUTER_E_PROVOCATION);
    fep->target = drawablep;
    futer_event_add(fep, origin);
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

/* make the drawable draw its contents on front (or back) and set flags accordingly
 * @param void *p the drawable
 */
void futer_drawable_draw(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    C();

    if (drawablep->state->visibility != FUTER_V_VISIBLE) return;

#if 0
    if (!drawablep->front
        || (!drawablep->back
            && (drawablep->traits & FUTER_TRAIT_WANT_BACKBUF))) {
        debugprintf(D_PLZ "late buffer alloc for ");
        FUPRINL(drawablep);
        futer_drawable_allocate_buffers(drawablep);
    }

    if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_CLEAR) {
        if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_USE_BACKBUF)
            drawablep->back->v->clear(drawablep->back);
        else drawablep->front->v->clear(drawablep->front);
    }
#endif

    /**
     * here the drawable's draw function is called and it does whatever
     * is necessary. first we check for a terrible footgun.
     *
     * for example, in case of button this chooses the right buffer to copy over.
     */
    if (drawablep->d.redraw != futer_drawable_draw)
        drawablep->d.redraw(drawablep);

    /**
     * at this point there is no excuse for not having one.
     */
    if (!drawablep->_drawinfo) {
        char *fdpstr = FUPR(drawablep);
        debugprintf(D_PRINT "can't draw %s, no drawinfo\n", fdpstr);
        free(fdpstr);
    }

#if 0
    if (drawablep->_drawinfo->flags & FUTER_DRAWINFO_USE_BACKBUF)
        drawablep->back->v->draw(
            drawablep->back, drawablep->_drawinfo, NULL
        );
    else
        drawablep->front->v->draw(
            drawablep->front, drawablep->_drawinfo, NULL
        );
#endif
}

/* send event fep to drawable p and make p react
 * @param void *p the drawable
 * @param futer_event *fep the event
 *
 * provokes surfaces recursively.
 */
void futer_drawable_process_event(void *p, futer_event_t *fep) {
    futer_drawable_t *drawablep;
    futer_surface_t *surfacep;

    _p_to_drawablep;
    surfacep = (futer_surface_t *) p;

    switch (fep->type) {
    case FUTER_E_BUTTON_PRESS:
        if (drawablep->d.click) drawablep->d.click(drawablep, fep);
        break;
    case FUTER_E_BUTTON_RELEASE:
        if (drawablep->d.unclick) drawablep->d.unclick(drawablep, fep);
        break;
    case FUTER_E_KEYUP:
        if (drawablep->d.keyup) drawablep->d.keyup(drawablep, fep);
        break;
    case FUTER_E_KEYDOWN:
        if (drawablep->d.keydown) drawablep->d.keydown(drawablep, fep);
        break;
    case FUTER_E_PROVOCATION:
        if (drawablep->traits & FUTER_TRAIT_SURFACE)
            futer_surface_provoke_recursively(
                surfacep, futer_thread_self()
            );
        drawablep->state->draw |= FUTER_S_MUST_UPDATE;
        break;
    default:
#ifdef FUTER_DEBUG_EVENTS
        {
            char *eventstrp, *drawablestrp;
            eventstrp    = FUPRINT(fep);
            drawablestrp = FUPRINT(drawablep);
            debugprintf(
                D_EV "%s received %s\n", drawablestrp, eventstrp
            );
            free(eventstrp);
            free(drawablestrp);
        }
#endif
        break;
    }
    drawablep->d.react(drawablep);
    futer_event_destroy(fep);
}

futer_drawinfo_t *futer_drawable_get_drawinfo(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    return drawablep->_drawinfo;
}

/* add a frame around subdrawable p on surface sp */
void futer_drawable_add_frame(void *sp, void *p) {
    futer_polyline_t *plp;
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
        EM16IFY(fdp->style, margin),
        EM16IFY(surfacep->style, padding)
    );
#endif

    corr     = EM16IFY(surfacep->style, padding) / 2;

    corr_x   = fdp->position->eff_x - corr;
    corr_y   = fdp->position->eff_y - corr;
    corr_w   = fdp->size->width + corr + corr;
    corr_h   = fdp->size->height + corr + corr;

    plp      = futer_polyline_new(3);

    plp->pen = &futer_gimme_pen(FUTER_COLPURP_BOTTOMRIGHT, fdp)[0];

    /* lower left -> upper left -> upper right */
    futer_polyline_add_point(plp, corr_x, corr_y + corr_h);
    futer_polyline_add_point(plp, corr_x, corr_y);
    futer_polyline_add_point(plp, corr_x + corr_w, corr_y);

    futer_drawinfo_add_primitive(surfacep->_drawinfo, plp);

    plp      = futer_polyline_new(3);

    plp->pen = &futer_gimme_pen(FUTER_COLPURP_TOPLEFT, fdp)[0];

    futer_polyline_add_point(plp, corr_x + corr_w, corr_y);
    futer_polyline_add_point(plp, corr_x + corr_w, corr_y + corr_h);
    futer_polyline_add_point(plp, corr_x, corr_y + corr_h);

    futer_drawinfo_add_primitive(surfacep->_drawinfo, plp);
}

/* print a string on a drawable with default font
 * @param void *p drawable
 * @param int32_t x x coordinate 
 * @param int32_t y y coordinate
 * @param futer_scale_factor scale how large text to print
 * @param futer_string *fsp the string to print
 * @returns futer_extents * the extents of the printed text
 */
futer_extents *futer_drawable_print(
    void *p, int32_t x, int32_t y, futer_scale_factor_t scale,
    futer_string_t *fsp
) {
    futer_transmogrifier_args_t *offset_argsp, *scale_argsp;
    futer_drawable_t *fdp;
    futer_extents *fexp;

    _p_to_fdp;

    FUCHECK(fsp, FUTYPE_STRING);

    offset_argsp = futer_transmogrifier_args_new(
        FUTER_TRANSMOGRIFIER_OFFSET, _xmogarg(x), _xmogarg(y)
    );
    scale_argsp = futer_transmogrifier_args_new(
        FUTER_TRANSMOGRIFIER_SCALE, _xmogarg(scale), _xmogarg(scale)
    );

    fdp->d.xmog_add(fdp, scale_argsp);
    fdp->d.xmog_add(fdp, offset_argsp);

    fexp = futer_render_text_get_real_extents(
        fsp, fdp->style->font, scale
    );

    futer_drawinfo_add_primitives(
        fdp->_drawinfo,
        futer_render_text_better(
            fsp,
            fdp->style->font,
            futer_gimme_rgb(FUTER_COLPURP_FG, fdp),
            1,
            fdp->xmogp
        )
    );

    fdp->d.xmog_del(fdp, offset_argsp);
    fdp->d.xmog_del(fdp, scale_argsp);

    return fexp;
}

/* print a string on a drawable with default font
 * @param void *p drawable
 * @param int32_t x x coordinate 
 * @param int32_t y y coordinate
 * @param futer_scale_factor scale how large text to print
 * @param const char *fmt the format string
 * @param ... arguments to the format string
 * @returns futer_extents * the extents of the printed text
 */
futer_extents *futer_drawable_asprintf(
    void *p, int32_t x, int32_t y, futer_scale_factor_t scale,
    const char *fmt, ...
) {
    futer_extents *extentp;
    futer_string_t *fsp;
    va_list va;
    char *tp;

    tp = NULL;

    va_start(va, fmt);
    vasprintf(&tp, fmt, va);
    va_end(va);

    fsp = futer_string_new(tp);

    free(tp);

    extentp = futer_drawable_print(p, x, y, scale, fsp);

    free(fsp);

    return extentp;
}

/* lock the drawable's mutex */
void futer_drawable_lock(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    pthread_mutex_lock(&drawablep->mutex);
}

/* unlock the drawable's mutex */
void futer_drawable_unlock(void *p) {
    futer_drawable_t *drawablep;

    _p_to_drawablep;

    pthread_mutex_unlock(&drawablep->mutex);
}
