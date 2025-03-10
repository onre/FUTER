#include "futer.h"
#include "futypes.h"
#include "fucros.h"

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


futer_position_t *futer_position_relative_to(void *p, void *p2) {
    futer_position_t *positionp;
    futer_drawable_t *surfacep;
    futer_drawable_t *searchp;
    futer_drawable_t *fdp;

    _p_to_fdp;

    surfacep = (futer_drawable_t *) p2;
    FUCHECK_DRAWABLE(surfacep);

    positionp = futer_position_copy(fdp->position);

    if (!fdp->surface)
        return NULL;

    searchp = fdp;

    {
        char *d1, *d2;
        d1 = FUPR(fdp);
        d2 = FUPR(surfacep);
#ifdef FUTER_DEBUG_POSITION
        debugprintf(D_WTF "%s searches for %s\n", d1, d2);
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
#ifdef FUTER_DEBUG_POSITION
            debugprintf(D_WTF ">> %s ... %s   %d %d\n", d1, d2,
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
