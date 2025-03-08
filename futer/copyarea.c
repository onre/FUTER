#include "futer.h"
#include "futypes.h"
#include "fucros.h"

futer_copyarea *futer_copyarea_new(int16_t srcx, int16_t srcy) {
    futer_copyarea *fcap;

    calloc_and_check(fcap, 1, sizeof(futer_copyarea));

    OF_FUTYPE(fcap, FUTYPE_COPYAREA);

    fcap->srcx = srcx;
    fcap->srcy = srcy;
    fcap->pen  = &futer->screen->copyarea_gc;

    return fcap;
}
