#include "futer.h"
#include "../os.h"
#include "../x11.h"

futer_primitives *futer_primitives_new(size_t n) {
    futer_primitives *ret;

    calloc_and_check(ret, 1, sizeof(futer_primitives));
    OF_FUTYPE(ret, FUTYPE_PRIMITIVES);

    calloc_and_check(ret->primitives, n, sizeof(futer_primitives *));
    ret->aprimitives = n;
    
    return ret;
}

void futer_primitives_add(futer_primitives *fprip,
                          futer_primitive *fp) {
    FUCHECK(fprip, FUTYPE_PRIMITIVES);

    if (fprip->nprimitives == fprip->aprimitives)
	reallocarray_and_check(fprip->primitives, (fprip->aprimitives *= 2), sizeof(futer_primitives *));

    fprip->primitives[fprip->nprimitives] = fp;
    fprip->nprimitives++;
}

void futer_primitives_clear(futer_primitives *fprip) {
    for (int i = 0; i < fprip->nprimitives; i++) {
	/**
	 * free things here
	 */
	memset(&fprip->primitives[i], 0, sizeof(futer_primitive));
    }
    fprip->nprimitives = 0;
}
