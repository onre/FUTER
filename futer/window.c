#include "futer.h"
#include "../os.h"
#include "../x11.h"

#include "drawinfo.h"
#include "event.h"

/**
 * 1. create 
 * 2. setup
 * 3. cheat a bit - only create the xcb window when absolutely have to
 * 4. use internal states to prevent wrong order
 */


futer_window *futer_window_create(futer_window_config *fwcp) {
    futer_window *fwp;

    fwp = calloc(1, sizeof(futer_window));
    if (!fwp)
        NOPE("calloc");

    OF_FUTYPE(fwp, FUTYPE_WINDOW);

    fwp->children =
        calloc(FUTER_INITIAL_CHILDREN, sizeof(futer_generic *));
    if (!fwp->children)
        NOPE("calloc");
    fwp->achildren = FUTER_INITIAL_CHILDREN;

    if (fwcp != NULL)
        fwp->config = fwcp;

    if (fwp->config) {
        fwp->position =
            futer_position_new(fwp->config->position.x,
                               fwp->config->position.y, 0, 0, 0, 0);

        fwp->size = futer_size_new(fwp->config->size.width,
                                   fwp->config->size.height);
    } else {
        fwp->position = futer_position_new(0, 0, 0, 0, 0, 0);
        fwp->size     = futer_size_new(640, 480);
    }

    fwp->style = futer_get_default_style();

    if (fwp->config && fwp->config->title)
        fwp->title = fwp->config->title;
    else
        fwp->title = futer_string_new("a window to the FUTER");

    fwp->screen = fuscreen;

    fwp->wstate = FUTER_W_INITIALIZED;
    fwp->error  = FUTER_W_NEED_RECALC;

    futer_add_window(fwp);

    return fwp;
}

futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title) {
    FUCHECK(fwp, FUTYPE_WINDOW);
    FUCHECK(title, FUTYPE_STRING);

    if (fwp->title)
        futer_string_destroy(fwp->title);

    fwp->title = title;

    xcb_change_property(fwp->screen->xcb_conn, XCB_PROP_MODE_REPLACE,
                        fwp->win, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8,
                        fwp->title->len, fwp->title->bytes);


    return fwp;
}

futer_window *futer_window_recalc(futer_window *fwp) {
    futer_drawable *p;
    uint16_t w, h, cnt;

    FUCHECK(fwp, FUTYPE_WINDOW);

    w   = fwp->size->width;
    h   = fwp->size->height;
    cnt = 0;

    for (int i = 0; i < fwp->nchildren; i++) {

        if ((p = fwp->children[i]) && IS_FU_DRAWABLE(p)
            && !p->state->error && p->_drawinfo != NULL) {

            p->position->eff_x = p->position->x;
            p->position->eff_y = p->position->y;

            if (p->position->horiz_placement == FUTER_POS_H_ABS) {
                switch (p->position->x_origin) {
                case FUTER_X_ORIGIN_LEFT:
                case FUTER_X_ORIGIN_PARENT:
                    break;
                case FUTER_X_ORIGIN_RIGHT:
                    p->position->eff_x += w;
                    break;
                };
            } else if (p->position->horiz_placement
                       == FUTER_POS_H_LEFT) {
                p->position->eff_x = p->style->margin;
            } else if (p->position->horiz_placement
                       == FUTER_POS_H_RIGHT) {
                p->position->eff_x =
                    w - p->style->margin - p->size->width;
            } else if (p->position->horiz_placement
                       == FUTER_POS_H_CENTER) {
                p->position->eff_x = w / 2 - (p->size->width / 2);
            }

            if (p->position->vert_placement == FUTER_POS_V_ABS) {
                switch (p->position->y_origin) {
                case FUTER_Y_ORIGIN_TOP:
                case FUTER_Y_ORIGIN_PARENT:
                    break;
                case FUTER_Y_ORIGIN_BOTTOM:
                    p->position->eff_y += h;
                    break;
                };
            } else if (p->position->vert_placement == FUTER_POS_V_TOP) {
                p->position->eff_y = p->style->margin;
            } else if (p->position->vert_placement
                       == FUTER_POS_V_BOTTOM) {
                p->position->eff_y =
                    h - p->style->margin - p->size->height;
            } else if (p->position->vert_placement
                       == FUTER_POS_V_CENTER) {
                p->position->eff_y = h / 2 - (p->size->height / 2);
            }

            dprintf(D_FUTER "recalc: child %d goes to %d, %d\n", i,
                    p->position->eff_x, p->position->eff_y);

            if (p->futype == FUTYPE_BUTTON) {
                if (!futer_window_has_hitbox(fwp, p))
                    futer_window_add_hitbox(
                        fwp,
                        futer_hitbox_new(p, p->size, p->position, 0));
            }

            cnt++;
        } else {
            dprintf(D_FUTER
                    "recalc: child %d problematic, skipping ...\n",
                    i);
        }
    }

    dprintf(D_FUTER "recalc: calculated %d/%d positions\n", cnt,
            fwp->nchildren);

    fwp->error &= ~FUTER_W_NEED_RECALC;

    return fwp;
}

static inline int in_hitbox(futer_position *pp, futer_hitbox *fhbp) {
    return (pp->x > fhbp->position->eff_x
            && pp->x < fhbp->position->eff_x + fhbp->size->width)
           && (pp->y > fhbp->position->eff_y
               && pp->y < fhbp->position->eff_y + fhbp->size->height);
}

void futer_window_process_event(futer_window *fwp, futer_event *fep) {
    futer_button *fbp;
    futer_drawable *p;

    switch (fep->type) {
    case FUTER_E_REFRESH_REQUEST:
        dprintf(D_MISC "recalc by request\n");
        fep->sender->refresh(fep->sender);
    case FUTER_E_REDRAW_REQUEST:
        dprintf(D_MISC "redraw by request\n");
        futer_draw((futer_drawable **) &fep->sender, 1);
        futer_flush();
        break;
    case FUTER_E_BUTTON_PRESS:
        for (int i = 0; i < fwp->nhitboxes; i++) {
            if (in_hitbox(fep->pos, fwp->hitboxes[i])) {

                if (fwp->hitboxes[i]->owner->futype == FUTYPE_BUTTON) {
                    fbp = (futer_button *) fwp->hitboxes[i]->owner;

                    futer_set_pressed((futer_drawable *) fbp);

                    switch (fbp->state->draw) {
                    case FUTER_S_NEED_RECALC:
                        dprintf(D_MISC "recalc\n");
                        fbp->refresh((futer_drawable *) fbp);
                    case FUTER_S_NEED_REDRAW:
                        dprintf(D_MISC "redraw\n");
                        futer_draw((futer_drawable **) &fbp, 1);
                        futer_flush();
                    default:
                        if (fbp->click)
                            fbp->click((futer_generic *) fbp, fep);
                        else
                            NOPE("hitbox without handler");
                        break;
                    }
                }
            }
        }
        break;
    case FUTER_E_BUTTON_RELEASE:
        p = futer_unset_pressed();
        if (p && p->futype == FUTYPE_BUTTON) {
            fbp = (futer_button *) p;
            futer_draw((futer_drawable **) &fbp, 1);
            futer_flush();
        }
        break;
    default:
        dprintf(D_MISC "got an event\n");
    }
}

void futer_window_clear(futer_window *fwp) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    xcb_clear_area(fwp->screen->xcb_conn, 0, fwp->win, 0, 0,
                   fwp->size->width, fwp->size->height);
}

futer_window *futer_window_draw(futer_window *fwp) {
    static uint64_t time_spent;
    uint64_t t_start;

    FUCHECK(fwp, FUTYPE_WINDOW);

    t_start = micros();

    if (fwp->error & FUTER_W_NEED_RECALC)
        futer_window_recalc(fwp);

    for (int i = 0; i < fwp->nchildren; i++)
        fwp->children[i]->refresh(fwp->children[i]);

    futer_draw(fwp->children, fwp->nchildren);

    futer_sync();

    time_spent = micros() - t_start;

    dprintf(D_PROF "%s: time spent: %ld.%06ld seconds\n", __FUNCTION__,
            time_spent / (uint64_t) 1000000, (time_spent % 1000000));
    return fwp;
}

futer_window *futer_window_add_child(futer_window *fwp,
                                     futer_drawable *child) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    reallocarray_and_check(fwp->children, (fwp->achildren *= 2),
                           sizeof(futer_drawable *));

    futer_drawable_check(child);

    fwp->children[fwp->nchildren] = child;
    child->window                 = fwp;

    fwp->nchildren++;
    return fwp;
}

futer_window *futer_window_map(futer_window *fwp) {
    C();

    FUCHECK(fwp, FUTYPE_WINDOW);

    if (fwp->error & FUTER_W_NEED_RECALC)
        futer_window_recalc(fwp);
    if (!(fwp->size->width))
        fwp->error |= FUTER_W_NEED_WIDTH;
    if (!(fwp->size->height))
        fwp->error |= FUTER_W_NEED_HEIGHT;
    if (!(fwp->style))
        fwp->error |= FUTER_W_NEED_STYLE;

    if (fwp->error)
        NOPE("need more config");

    if (!(fwp->wstate & FUTER_W_XCB_CREATED))
        futer_window_xcb_create(fwp);

    xcb_map_window(fwp->screen->xcb_conn, fwp->win);

    xcb_flush(fwp->screen->xcb_conn);

    futer_events_start();

    return fwp;
}

futer_window *futer_window_xcb_create(futer_window *fwp) {
    uint32_t mask;
    uint32_t values[4];

    FUCHECK(fwp, FUTYPE_WINDOW);

    memset(&values, 0, sizeof values);

    mask      = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;

    values[0] = fwp->screen->xcb_screen->black_pixel;
    values[1] =
        XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_STRUCTURE_NOTIFY
        | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY
        | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT
        | XCB_EVENT_MASK_VISIBILITY_CHANGE | XCB_EVENT_MASK_BUTTON_PRESS
        | XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_ENTER_WINDOW
        | XCB_EVENT_MASK_LEAVE_WINDOW | XCB_EVENT_MASK_KEY_PRESS
        | XCB_EVENT_MASK_KEY_RELEASE | XCB_EVENT_MASK_RESIZE_REDIRECT;

    if (!(fwp->wstate & FUTER_W_INITIALIZED))
        NOPE("fwp not FUTER_W_INITIIALIZED");

    fwp->win = xcb_generate_id(fwp->screen->xcb_conn);

    xcb_create_window(
        fwp->screen->xcb_conn,         /* connection */
        XCB_COPY_FROM_PARENT,          /* color depth, get from root */
        fwp->win,                      /* window id */
        fwp->screen->xcb_screen->root, /* parent */
        fwp->config->position.x,       /* desired xpos */
        fwp->config->position.y,       /* desired ypos */
        fwp->config->size.width,       /* width */
        fwp->config->size.height,      /* height */
        0,                             /* border */
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        fwp->screen->xcb_screen->root_visual, mask, values);

    fwp->wstate |= FUTER_W_XCB_CREATED;

    xcb_flush(fwp->screen->xcb_conn);
    futer_check_xcb_error();

    futer_palette_gc_init(fwp->screen->palette, fwp);

    fwp->screen->palette->bg =
        &fwp->screen->palette->pen(FUTER_BLACK, 1);
    fwp->screen->palette->fg =
        &fwp->screen->palette->pen(FUTER_LTGRAY, 1);
    fwp->screen->palette->ooh =
        &fwp->screen->palette->pen(FUTER_MAGENTA, 1);
    fwp->screen->palette->wow =
        &fwp->screen->palette->pen(FUTER_LTBLUE, 1);

    xcb_aux_sync(fwp->screen->xcb_conn);
    futer_check_xcb_error();

    return fwp;
}

void futer_window_add_hitbox(futer_window *fwp, futer_hitbox *fhbp) {
    FUCHECK(fwp, FUTYPE_WINDOW);

    if (!fhbp)
        return;

    FUCHECK(fhbp, FUTYPE_HITBOX);

    if (!fwp->hitboxes)
        calloc_and_check(fwp->hitboxes,
                         (fwp->ahitboxes = FUTER_INITIAL_DRAWABLES),
                         sizeof(futer_hitbox *));
    else if (fwp->nhitboxes == fwp->ahitboxes)
        reallocarray_and_check(fwp->hitboxes, (fwp->ahitboxes *= 2),
                               sizeof(futer_hitbox *));

    fwp->hitboxes[fwp->nhitboxes] = fhbp;
    fwp->nhitboxes++;
}

int futer_window_has_hitbox(futer_window *fwp, futer_drawable *fdp) {
    for (int i = 0; i < fwp->nhitboxes; i++)
        if (fwp->hitboxes[i]->owner == fdp)
            return 1;
    return 0;
}
