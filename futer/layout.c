#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "event.h"

void futer_layout_drawables(void *pp, int nthings, uint16_t w,
                            uint16_t h) {
    futer_drawable_t **itemsp, *fdp;
    uint16_t cnt;

    itemsp = (futer_drawable_t **) pp;

    cnt    = 0;

    for (int i = 0; i < nthings; i++) {
        if (!itemsp[i])
            NOPE("in-between missing drawable?");

        FUCHECK_DRAWABLE(itemsp[i]);

        fdp = itemsp[i];
        if (!fdp->state)
            NOPE("drawable without state?");

        if (!fdp->state->error && fdp->_drawinfo != NULL) {
            FUCHECK_DRAWABLE(fdp);

            fdp->position->eff_x = fdp->position->x;
            fdp->position->eff_y = fdp->position->y;

            switch (fdp->placement->mode) {
            case FUTER_PLACEMENT_ABSOLUTE:

                switch (fdp->placement->x_origin) {
                case FUTER_X_ORIGIN_LEFT:
                    break;
                case FUTER_X_ORIGIN_PARENT:
                    fdp->position->eff_x +=
                        fdp->surface->position->eff_x;
                    break;
                case FUTER_X_ORIGIN_RIGHT:
                    fdp->position->eff_x += w;
                    break;
                default:
                    break;
                };

                switch (fdp->placement->y_origin) {
                case FUTER_Y_ORIGIN_TOP:
                    break;
                case FUTER_Y_ORIGIN_PARENT:
                    fdp->position->eff_y +=
                        fdp->surface->position->eff_y;
                    break;
                case FUTER_Y_ORIGIN_BOTTOM:
                    fdp->position->eff_y += h;
                    break;
                default:
                    break;
                };
                break;
            case FUTER_PLACEMENT_GRAVITATIONAL:
                if (fdp->placement->horiz_placement
                    == FUTER_POS_H_LEFT) {
                    fdp->position->eff_x = EM16IFY(fdp->style, margin);
                } else if (fdp->placement->horiz_placement
                           == FUTER_POS_H_RIGHT) {
                    fdp->position->eff_x = w
                                           - EM16IFY(fdp->style, margin)
                                           - fdp->size->width;
                } else if (fdp->placement->horiz_placement
                           == FUTER_POS_H_CENTER) {
                    fdp->position->eff_x =
                        w / 2 - (fdp->size->width / 2);
                }

                if (fdp->placement->vert_placement == FUTER_POS_V_TOP) {
                    fdp->position->eff_y = EM16IFY(fdp->style, margin);
                } else if (fdp->placement->vert_placement
                           == FUTER_POS_V_BOTTOM) {
                    fdp->position->eff_y = h
                                           - EM16IFY(fdp->style, margin)
                                           - fdp->size->height;
                } else if (fdp->placement->vert_placement
                           == FUTER_POS_V_CENTER) {
                    fdp->position->eff_y =
                        h / 2 - (fdp->size->height / 2);
                }
                break;
            case FUTER_PLACEMENT_CORNER:
                NOPE("not yet");
                break;
            default:
                NOPE("invalid mode");
                break;
            }

#ifdef FUTER_DEBUG_LAYOUT
            char *debugstr2;
            debugstr2 = FUPR(fdp);
            debugprintf(D_FUTER "layout: %s goes to %d, %d\n",
                        debugstr2, fdp->position->eff_x,
                        fdp->position->eff_y);
            free(debugstr2);
#endif

            cnt++;
        } else {
            debugprintf(D_FUTER
                        "layout: child %d problematic, skipping ...\n",
                        i);
        }
    }
#ifdef FUTER_DEBUG_LAYOUT
    debugprintf(D_FUTER "layout: calculated %d/%d positions\n", cnt,
                nthings);
#endif
}

void futer_layout_drawables_on_drawable(void *p, void *pp,
                                        int nthings) {
    futer_surface_t *surfacep;

    _p_to_surfacep;

    futer_layout_drawables(pp, nthings, surfacep->size->width,
                           surfacep->size->height);
}
