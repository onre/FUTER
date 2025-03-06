#include "futer.h"
#include "fucros.h"

#include "hershey.h"
#include "font.h"
#include "x11str.h"
#include "smallstamps.h"

#include "drawinfo.h"
#include "print.h"
#include "event.h"

#include "xcb.h"

futer_t *futer;

uint32_t futid_create(void) {
    uint32_t futid;

    pthread_mutex_lock(&futer->mutex.futid_create);

    futid = futer->next_free_futid;
    futer->next_free_futid++;

    pthread_mutex_unlock(&futer->mutex.futid_create);

    return futid;
}

void futer_add_window(futer_window *fwp) {
    if (futer->screen->awindows == futer->screen->nwindows) {
        reallocarray_and_check(futer->screen->windows,
                               futer->screen->nwindows * 2,
                               sizeof(futer_window *));
    }

    futer->screen->windows[futer->screen->nwindows] = fwp;
    futer->screen->nwindows++;
}

void futer_recalc_all_windows(void) {
    dprintf(D_WTF "WHY\n");
    for (int i = 0; i < futer->screen->nwindows; i++)
        futer_window_recalc(
            (futer_drawable *) futer->screen->windows[i]);
}

void futer_draw_all_windows(void) {
    dprintf(D_WTF "WHY\n");
    for (int i = 0; i < futer->screen->nwindows; i++)
        futer_window_refresh(
            (futer_drawable *) futer->screen->windows[i]);
}

futer_screen *futer_get_screen(void) { return futer->screen; }

void futer_deinit(void) { dprintf(D_MISC "...see you?\n"); }

void futer_yield(void) {
    dprintf(D_HAPPY "~~ Sleeping Beauty emulation mode activated ~~\n");
    while (1)
        pause();
}

void futer_is_now(void) {
    dprintf(D_MISC "kicking off the interval timer...\n");
    futer_interval_on();
    futer_yield();
}

futer_state *futer_state_new(void) {
    futer_state *ret;

    calloc_and_check(ret, 1, sizeof(futer_state));

    ONE_OF_FUTYPE(ret, FUTYPE_STATE);

    return ret;
}

futer_point *futer_point_new(int16_t x, int16_t y) {
    futer_point *ret;

    calloc_and_check(ret, 1, sizeof(futer_point));

    ret->x = x;
    ret->y = y;

    return ret;
}

futer_size_t *futer_size_new(uint16_t width, uint16_t height) {
    futer_size_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_size_t));

    OF_FUTYPE(ret, FUTYPE_SIZE);

    ret->width  = width;
    ret->height = height;

    return ret;
}

void futer_draw(futer_drawable **fdpp, size_t n) {
    if (!fdpp || !n)
        return;

    for (int i = 0; i < n; i++) {
        FUCHECK_DRAWABLE(fdpp[i]);

        if (!fdpp[i]->_drawinfo) {
            char *str;

            str = FUPRINT(fdpp[i]);
            dprintf(D_MISC "skipping %s because of missing drawinfo\n",
                    str);
            free(str);
            continue;
        }

        if (fdpp[i]->_drawinfo->flags & FUTER_DRAWINFO_NOT_ON_SURFACE) {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->xcb_drawable, fdpp[i]->position);
        } else {
            futer_draw_one_on_xcb_drawable(
                fdpp[i], fdpp[i]->surface->xcb_drawable,
                fdpp[i]->position);
        }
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


futer_placement_t *futer_placement_copy(futer_placement_t *srcfpp) {
    futer_placement_t *fpp;

    calloc_and_check(fpp, 1, sizeof(futer_placement_t));

    OF_FUTYPE(fpp, FUTYPE_PLACEMENT);

    fpp->x_origin        = srcfpp->x_origin;
    fpp->y_origin        = srcfpp->y_origin;
    fpp->horiz_placement = srcfpp->horiz_placement;
    fpp->vert_placement  = srcfpp->vert_placement;

    return fpp;
}

futer_placement_t *
futer_placement_new(futer_placement_mode_enum mode,
                    futer_coordinate_x_origin_enum x_origin,
                    futer_coordinate_y_origin_enum y_origin,
                    futer_placement_gravitational_h_enum h_place,
                    futer_placement_gravitational_v_enum v_place) {
    futer_placement_t *placementp;

    calloc_and_check(placementp, 1, sizeof(futer_placement_t));

    OF_FUTYPE(placementp, FUTYPE_PLACEMENT);

    placementp->mode     = mode ? mode : FUTER_PLACEMENT_ABSOLUTE;
    placementp->x_origin = x_origin ? x_origin : FUTER_X_ORIGIN_LEFT;
    placementp->y_origin = y_origin ? y_origin : FUTER_Y_ORIGIN_TOP;
    placementp->horiz_placement = h_place ? h_place : FUTER_POS_H_LEFT;
    placementp->vert_placement  = v_place ? v_place : FUTER_POS_V_TOP;

    return placementp;
}

futer_position_t *futer_position_copy(futer_position_t *srcfpp) {
    futer_position_t *positionp;

    calloc_and_check(positionp, 1, sizeof(futer_position_t));

    OF_FUTYPE(positionp, FUTYPE_POSITION);

    positionp->x = srcfpp->x;
    positionp->y = srcfpp->y;

    return positionp;
}

futer_position_t *futer_position_new(int16_t x, int16_t y) {
    futer_position_t *positionp;

    calloc_and_check(positionp, 1, sizeof(futer_position_t));

    OF_FUTYPE(positionp, FUTYPE_POSITION);

    positionp->x = x;
    positionp->y = y;

    return positionp;
}

futer_hitbox *futer_hitbox_new(futer_drawable *fdp, futer_size_t *fszp,
                               futer_position_t *fpp, int16_t z) {
    futer_hitbox *hitboxp;

    FUCHECK_DRAWABLE(fdp);

    calloc_and_check(hitboxp, 1, sizeof(futer_hitbox));

    OF_FUTYPE(hitboxp, FUTYPE_HITBOX);

    hitboxp->owner = fdp;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        hitboxp->size = fszp;
    } else
        hitboxp->size = fdp->size;

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        hitboxp->position = fpp;
    } else
        hitboxp->position = fdp->position;

    hitboxp->z = z;

    return hitboxp;
}

void futer_set_pressed(void *p) {
    futer_drawable *fdp;

    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);

    futer->pressed              = fdp;
    futer->pressed->state->draw = FUTER_S_NEED_RECALC;
    futer->pressed->refresh(futer->pressed);
    if (futer->pressed->surface)
        futer->pressed->surface->refresh(futer->pressed->surface);
}

void futer_set_focused(void *p) {
    futer_drawable *prevfocused;
    futer_drawable *fdp;

    _p_to_fdp;

    FUCHECK_DRAWABLE(fdp);
    prevfocused = NULL;

    if (futer->focused)
        prevfocused = futer->focused;

    futer->focused              = fdp;
    futer->focused->state->draw = FUTER_S_NEED_RECALC;

    if (!prevfocused)
        return;
    prevfocused->state->draw = FUTER_S_NEED_RECALC;
    prevfocused->refresh(prevfocused);
    if (prevfocused->surface)
        prevfocused->surface->refresh(prevfocused->surface);
}

futer_drawable *futer_unset_pressed(void) {
    futer_drawable *ppressed;

    ppressed       = futer->pressed;
    futer->pressed = NULL;
    if (!ppressed)
        return NULL;
    FUCHECK_DRAWABLE(ppressed);
    ppressed->state->draw = FUTER_S_NEED_RECALC;
    ppressed->refresh(ppressed);
    if (ppressed->surface)
        ppressed->surface->refresh(ppressed->surface);
    return ppressed;
}

void futer_print_stats(void) {
    eprintf("\n  ...so, all in all,\n");
    eprintf("    in the %ld seconds of glory,\n",
            time(NULL) - futer->started);
    eprintf("        the following took place:\n\n");
    eprintf("                       %8ld ticks tocked\n",
            futer->stats.ticks);
    eprintf("                       %8ld XCB ids generated\n",
            futer->stats.xcbids);
    eprintf("                       %8ld threads kicked off\n",
            futer->stats.threads);
    eprintf("                       %8ld XCB events received\n",
            futer->stats.xcbevents);
    eprintf("                       %8hu lookup tables calculated\n",
            futer->stats.luts);
    eprintf(
        "                       %8ld lookup tables served from cache\n",
        futer->stats.cached_luts);
#if 0
    eprintf("                       %8ld drawinfo cache hits\n",
            futer->stats.dichits);
    eprintf("                       %8ld drawinfo cache misses\n",
            futer->stats.dicmisses);
#endif
    eprintf("                       %8ld internal events processed\n",
            futer->stats.events);
    eprintf("                              0 fucks given\n");
}

void futer_panic(char *why) {
    eprintf("\n\nSuddenly, the dungeon collapses!\n");
    eprintf("Do you want your posssessions identified? \n\n");
    eprintf(" a ........ %s\n", why);
    eprintf("\n\n");

    exit(254);
    __builtin_unreachable();
}

void futer_quit(int retval) {
    for (int i = 0; i < futer->screen->nwindows; i++) {
        xcb_unmap_window(futer->screen->xcb_conn,
                         futer->screen->windows[i]->xcb_window);
    }
    xcb_disconnect(futer->screen->xcb_conn);

    futer_print_stats();

    dprintf("\n\t\t" D_WOW "kthxbai " D_WOW "\n\n");

    exit(retval);
    __builtin_unreachable();
}

futer_copyarea *futer_copyarea_new(int16_t srcx, int16_t srcy) {
    futer_copyarea *fcap;

    calloc_and_check(fcap, 1, sizeof(futer_copyarea));

    OF_FUTYPE(fcap, FUTYPE_COPYAREA);

    fcap->srcx = srcx;
    fcap->srcy = srcy;
    fcap->pen  = &futer->screen->copyarea_gc;

    return fcap;
}

xcb_gcontext_t *futer_gimme_pen(futer_color_purpose_enum purpose,
                                void *p) {
    futer_drawable *fdp;

    if (p) {
        FUCHECK_DRAWABLE(p);
        _p_to_fdp;

        if (!fdp->style)
            dprintf(D_ERR "drawable has no style\n");
        else if (!fdp->style->color_scheme)
            dprintf(D_ERR "drawable style has no color scheme\n");
        else if (!fdp->style->color_scheme->entries[purpose])
            dprintf(D_ERR "color scheme has no entry for %d\n",
                    purpose);
        else
            return fdp->style->color_scheme->entries[purpose]->gc;
    }

    if (!futer->color_scheme || !futer->color_scheme->entries[purpose])
        NOPE("default color scheme broken");

    return futer->color_scheme->entries[purpose]->gc;
}

futer_color_scheme_t *futer_color_scheme_new(void) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(schemep->entries, FUTER_NCOLPURPS,
                     sizeof(futer_palette_entry_t *));

    schemep->aentries = FUTER_NCOLPURPS;

    return schemep;
}

futer_color_scheme_t *
futer_color_scheme_copy(futer_color_scheme_t *srcschemep) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(schemep->entries, FUTER_NCOLPURPS,
                     sizeof(futer_palette_entry_t *));

    for (int i = 0; i < FUTER_NCOLPURPS; i++)
        schemep->entries[i] = srcschemep->entries[i];

    schemep->aentries = schemep->nentries = FUTER_NCOLPURPS;

    return schemep;
}

futer_window *futer_find_window(void *p) {
    futer_drawable *fdp;

    _p_to_fdp;

    do {
        fdp = fdp->surface;
        if (fdp->futype == FUTYPE_WINDOW)
            return (futer_window *) fdp;
    } while (fdp->surface != fdp);
    return NULL;
}

futer_position_t *futer_position_relative_to(void *p, void *p2) {
    futer_position_t *positionp;
    futer_drawable *surfacep;
    futer_drawable *searchp;
    futer_drawable *fdp;

    _p_to_fdp;

    surfacep = (futer_drawable *) p2;
    FUCHECK_DRAWABLE(surfacep);

    positionp = futer_position_copy(fdp->position);

    if (!fdp->surface)
        return NULL;

    searchp = fdp;

    {
        char *d1, *d2;
        d1 = FUPR(fdp);
        d2 = FUPR(surfacep);
#if 0
        dprintf(D_WTF "%s searches for %s\n", d1, d2);
#endif
        free(d1);
        free(d2);
    }

    positionp->eff_x = fdp->position->eff_x;
    positionp->eff_y = fdp->position->eff_y;

    do {
        FUCHECK_DRAWABLE(searchp);

        positionp->eff_x += searchp->surface->position->eff_x;
        positionp->eff_y += searchp->surface->position->eff_y;

        {
            char *d1, *d2;
            d1 = FUPR(searchp);
            d2 = FUPR(surfacep);
#if 0
            dprintf(D_WTF ">> %s ... %s   %d %d\n", d1, d2,
                    positionp->eff_x, positionp->eff_y);
#endif
            free(d1);
            free(d2);
        }

        if (searchp == surfacep) {
            return positionp;
        } else if (searchp == searchp->surface) {
            break;
        } else {
            searchp = searchp->surface;
        }
    } while (searchp->surface);

    free(positionp);
    return NULL;
}
