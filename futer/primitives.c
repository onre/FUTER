#include "futer.h"
#include "os.h"
#include "fucros.h"

futer_primitives *futer_primitives_new(size_t n) {
    futer_primitives *ret;

    calloc_and_check(ret, 1, sizeof(futer_primitives));
    OF_FUTYPE(ret, FUTYPE_PRIMITIVELIST);

    calloc_and_check(ret->primitives, n, sizeof(futer_primitives *));
    ret->aprimitives = n;

    return ret;
}

void futer_primitives_add(futer_primitives *fprip,
                          futer_primitive *fp) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);
    FUCHECK_PRIMITIVE(fp);

    if (fprip->nprimitives == fprip->aprimitives)
        reallocarray_and_check(fprip->primitives,
                               (fprip->aprimitives *= 2),
                               sizeof(futer_primitives *));

    fprip->primitives[fprip->nprimitives] = fp;
    fprip->nprimitives++;
}

void futer_primitives_clear(futer_primitives *fprip) {
    futer_polyline *plp;
    futer_polyfill *pfp;
    futer_polyrect *prp;

    for (int i = 0; i < fprip->nprimitives; i++) {
        /**
	 * free things here
	 */
        if (fprip->primitives[i]) {
            switch (fprip->primitives[i]->futype) {
            case FUTYPE_POLYLINE:
                plp = (futer_polyline *) fprip->primitives[i];
                for (int pi = 0; pi < plp->npoints; pi++)
                    free(plp->points[pi]);
                free(plp->points);
                free(plp);
                break;
            case FUTYPE_POLYFILL:
                pfp = (futer_polyfill *) fprip->primitives[i];
                for (int pi = 0; pi < pfp->npoints; pi++)
                    free(pfp->points[pi]);
                free(pfp->points);
                free(pfp);
                break;
            case FUTYPE_POLYRECT:
                prp = (futer_polyrect *) fprip->primitives[i];
                for (int pi = 0; pi < prp->nrects; pi++)
                    free(prp->rects[pi]);
                free(prp->rects);
                free(prp);
                break;
            default:
                free(fprip->primitives[i]);
                break;
            }
        }
    }
    fprip->nprimitives = 0;
}

void futer_primitives_destroy(futer_primitives *fprip) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);

    free(fprip->primitives);
    free(fprip);
}
