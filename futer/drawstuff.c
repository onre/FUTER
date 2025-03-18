#include "futer.h"
#include "futypes.h"
#include "drawinfo.h"
#include "fucros.h"
#include "xcb.h"
#include "gfxbuf.h"

void futer_drawstuff_recalc(void *p) {
    futer_drawstuff *drawstuffp;

    _p_to_drawstuffp;

    drawstuffp->_drawinfo->size     = drawstuffp->size;
    drawstuffp->_drawinfo->position = drawstuffp->position;

    /*
      futer_primitives_clear(drawstuffp->_drawinfo->primitives);
    */

    drawstuffp->_drawinfo->flags |= FUTER_DRAWINFO_CLEAR;
}

void futer_drawstuff_clear(futer_drawstuff *drawstuffp) {
    FUCHECK(drawstuffp, FUTYPE_DRAWSTUFF);

    C();

    drawstuffp->front->v->clear(drawstuffp->front);

    futer_primitives_clear(drawstuffp->_drawinfo->primitives);
}

void futer_drawstuff_add_primitive(
    futer_drawstuff *drawstuffp, futer_primitive *fp
) {
    FUCHECK(drawstuffp, FUTYPE_DRAWSTUFF);
    FUCHECK_PRIMITIVE(fp);

    futer_drawinfo_add_primitive(drawstuffp->_drawinfo, fp);
}

futer_drawstuff *
futer_drawstuff_new(futer_size_t *fszp, futer_position_t *fpp) {
    futer_drawstuff *ret;

    calloc_and_check(ret, 1, sizeof(futer_drawstuff));

    ONE_OF_FUTYPE(ret, FUTYPE_DRAWSTUFF);

    futer_drawable_init(ret);
    ret->d.recalc = futer_drawstuff_recalc;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        ret->d.set_size((futer_drawable_t *) ret, fszp);
    }

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        ret->d.set_position((futer_drawable_t *) ret, fpp);
    }

    return ret;
}
