#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"

void futer_drawstuff_recalc(void *p) {
    futer_drawstuff *drawstuffp;

    _p_to_drawstuffp;

    drawstuffp->_drawinfo->size     = drawstuffp->size;
    drawstuffp->_drawinfo->position = drawstuffp->position;

    /*
      futer_primitives_clear(drawstuffp->_drawinfo->primitives);
    */

    dprintf(D_ANGSTA);
    for (int i = 0; i < drawstuffp->_drawinfo->primitives->nprimitives;
         i++) {
        if (!drawstuffp->_drawinfo->primitives->primitives[i]->pen) {
            drawstuffp->_drawinfo->primitives->primitives[i]->pen =
                &drawstuffp->pens[0];
            dprintf(".");
        } else if (!*drawstuffp->_drawinfo->primitives->primitives[i]
                         ->pen) {
            *drawstuffp->_drawinfo->primitives->primitives[i]->pen =
                drawstuffp->pens[0];
            dprintf(
                D_HMM
                "never mind the soap, just don't drop the pen" D_ENDHMM);
        }
    }

    dprintf(" ...and it's over\n" D_GANGSTA "no, really, I'm fine\n");

    drawstuffp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;

    drawstuffp->state->draw |= FUTER_S_NEED_REDRAW;
}

void futer_drawstuff_clear(futer_drawstuff *drawstuffp) {
    FUCHECK(drawstuffp, FUTYPE_DRAWSTUFF);

    C();

    futer_clear_xcb_drawable(drawstuffp, drawstuffp->xcb_drawable);

    futer_primitives_clear(drawstuffp->_drawinfo->primitives);
}

void futer_drawstuff_add_primitive(futer_drawstuff *drawstuffp,
                                   futer_primitive *fp) {
    FUCHECK(drawstuffp, FUTYPE_DRAWSTUFF);
    FUCHECK_PRIMITIVE(fp);

    futer_drawinfo_add_primitive(drawstuffp->_drawinfo, fp);
}

futer_drawstuff *futer_drawstuff_new(futer_size_t *fszp,
                                     futer_position_t *fpp) {
    futer_drawstuff *ret;

    calloc_and_check(ret, 1, sizeof(futer_drawstuff));

    ONE_OF_FUTYPE(ret, FUTYPE_DRAWSTUFF);

    futer_drawable_init((futer_drawable *) ret, futer_drawable_refresh,
                        futer_drawstuff_recalc, futer_drawable_draw);

    ret->pens[0] = futer->screen->palette->pen(FUTER_GREEN, 1);
    ret->pens[1] = futer->screen->palette->pen(FUTER_LTGREEN, 1);

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        ret->set_size((futer_drawable *) ret, fszp);
    }

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        ret->set_position((futer_drawable *) ret, fpp);
    }

    return ret;
}
