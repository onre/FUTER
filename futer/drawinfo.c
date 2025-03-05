#include "futer.h"
#include "fucros.h"
#include "hershey.h"

#include "drawinfo.h"

/*
 * dumps primitives to given drawinfo and free fprip. primitives are
 * freed by whoever draws them.
 */
void futer_drawinfo_add_primitives(futer_drawinfo *fdip,
                                   futer_primitives *fprip) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);
    for (int i = 0; i < fprip->nprimitives; i++)
        futer_drawinfo_add_primitive(fdip, fprip->primitives[i]);
    futer_primitives_destroy(fprip);
}

void futer_drawinfo_add_primitive(futer_drawinfo *fdip, void *p) {
    futer_primitive *fp;
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    fp = (futer_primitive *) p;
    FUCHECK_PRIMITIVE(fp);
    futer_primitives_add(fdip->primitives, fp);
}

futer_drawinfo *futer_drawinfo_new(size_t n) {
    futer_drawinfo *ret;

    calloc_and_check(ret, 1, sizeof(futer_drawinfo));
    ONE_OF_FUTYPE(ret, FUTYPE_DRAWINFO);

    ret->primitives = futer_primitives_new(FUTER_INITIAL_DRAWABLES);

    return ret;
}

void futer_drawinfo_stroy(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    free(fdip->primitives);
    free(fdip);
}

/**
 * wrap the primitives.c function to have the free() logic in one place only
 */
void futer_drawinfo_clear_primitives(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_primitives_clear(fdip->primitives);
}


#if 0

/* someday, do this. idea is to calculate what goes thru the box and
   clip */
futer_drawinfo *futer_drawinfo_copy(futer_drawinfo *srcp, int16_t x,
                                    int16_t y, uint16_t width,
                                    uint16_t height) {
    futer_drawinfo *dstp;

    dstp = futer_drawinfo_new(22);

    for (int i = 0; i < srcp->primitives->nprimitives; i++)
	;


    
    return dstp;
}
#endif



#if 0
futer_generic **futer_drawinfo_new_primitives(size_t n) {
    futer_generic **ret;

    calloc_and_check(ret, (n ? n : FUTER_INITIAL_DRAWABLES),
                     sizeof(futer_generic *));
    return ret;
}

/**
 * attempt to free all primitives and the primitive list
 */
void futer_drawinfo_zero_primitives(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_drawinfo_clear_primitives(fdip);
    free(fdip->primitives);
    fdip->nprimitives = 0;
    fdip->aprimitives = 0;
}

/**
 * attempt to free all primitives, then set all primitive
 * list entries to zero
 */
void futer_drawinfo_clear_primitives(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    for (int i = 0; i < fdip->nprimitives; i++)
        if (fdip->primitives[i])
            free(fdip->primitives[i]);

    memset(fdip->primitives, 0,
           fdip->aprimitives * sizeof(futer_generic *));
    fdip->nprimitives = 0;
}

/**
 * clear and reallocate the primitive list.
 */
void futer_drawinfo_reallocate_primitives(futer_drawinfo *fdip,
                                          size_t n) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_drawinfo_clear_primitives(fdip);

    reallocarray_and_check(fdip->primitives,
                           n ? n : FUTER_INITIAL_DRAWABLES,
                           sizeof(futer_generic *));
    fdip->aprimitives = n ? n : FUTER_INITIAL_DRAWABLES;

    futer_drawinfo_clear_primitives(fdip);
}
#endif
