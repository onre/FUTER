#include "futer.h"
#include "os.h"
#include "fucros.h"

futer_primitives_t *futer_primitives_new(size_t n) {
    futer_primitives_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_primitives_t));
    OF_FUTYPE(ret, FUTYPE_PRIMITIVELIST);

    calloc_and_check(ret->primitives, n, sizeof(futer_primitives_t *));
    ret->aprimitives = n;

    return ret;
}

void futer_primitives_add(
    futer_primitives_t *fprip, futer_primitive *fp
) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);
    FUCHECK_PRIMITIVE(fp);

    if (fprip->nprimitives == fprip->aprimitives)
        reallocarray_and_check(
            fprip->primitives,
            (fprip->aprimitives *= 2),
            sizeof(futer_primitives_t *)
        );

    fprip->primitives[fprip->nprimitives] = fp;
    fprip->nprimitives++;
}

/* make a copy of the primitives collection and all the primitives in it
 */
futer_primitives_t *futer_primitives_copy(futer_primitives_t *src) {
    futer_primitives_t *dst;

    FUCHECK(src, FUTYPE_PRIMITIVELIST);

    dst = futer_primitives_new(src->nprimitives);

    for (int i = 0; i < src->nprimitives; i++)
        switch (src->primitives[i]->futype) {
        case FUTYPE_POLYLINE:
            futer_primitives_add(
                dst,
                (futer_primitive *) futer_polyline_copy(
                    (futer_polyline_t *) src->primitives[i]
                )
            );
            break;
        case FUTYPE_POLYFILL:
            futer_primitives_add(
                dst,
                (futer_primitive *) futer_polyfill_copy(
                    (futer_polyfill_t *) src->primitives[i]
                )
            );
            break;
        case FUTYPE_POLYRECT:
            futer_primitives_add(
                dst,
                (futer_primitive *) futer_polyrect_copy(
                    (futer_polyrect_t *) src->primitives[i]
                )
            );
            break;
        case FUTYPE_POLYSEGMENT:
            futer_primitives_add(
                dst,
                (futer_primitive *) futer_polysegment_copy(
                    (futer_polysegment_t *) src->primitives[i]
                )
            );
            break;
        default:
            break;
        }

    return dst;
}

/* clear the primitive list but do not free the primitives */
void futer_primitives_empty(futer_primitives_t *fprip) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);

    for (int i = 0; i < fprip->nprimitives; i++)
        fprip->primitives[i] = NULL;
}

/* clear the primitive list and free the primitives */
void futer_primitives_clear(futer_primitives_t *fprip) {
    futer_polyline_t *plp;
    futer_polyfill_t *pfp;
    futer_polyrect_t *prp;

    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);

    for (int i = 0; i < fprip->nprimitives; i++) {
        /**
	 * free things here
	 */
        if (fprip->primitives[i]) {
            switch (fprip->primitives[i]->futype) {
            case FUTYPE_POLYLINE:
                plp = (futer_polyline_t *) fprip->primitives[i];
                for (int pi = 0; pi < plp->npoints; pi++)
                    free(plp->points[pi]);
                free(plp->points);
                free(plp);
                break;
            case FUTYPE_POLYFILL:
                pfp = (futer_polyfill_t *) fprip->primitives[i];
                for (int pi = 0; pi < pfp->npoints; pi++)
                    free(pfp->points[pi]);
                free(pfp->points);
                free(pfp);
                break;
            case FUTYPE_POLYRECT:
                prp = (futer_polyrect_t *) fprip->primitives[i];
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

void futer_primitives_destroy(futer_primitives_t *fprip) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);

    free(fprip->primitives);
    free(fprip);
}
