#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

futer_generic **futer_first_primitive(futer_drawinfo *fdip) {
    fdip->nprimitives = 0;
    return &fdip->primitives[0];
}

futer_generic **futer_next_primitive(futer_drawinfo *fdip) {
    if (fdip->nprimitives == fdip->aprimitives)
        reallocarray_and_check(fdip->primitives,
                               (fdip->aprimitives *= 2),
                               sizeof(futer_generic *));

    return &fdip->primitives[fdip->nprimitives++];
}

futer_drawinfo *futer_drawinfo_new(size_t n) {
    futer_drawinfo *ret;
    size_t nn;
    nn = n;

    calloc_and_check(ret, 1, sizeof(futer_drawinfo));
    ONE_OF_FUTYPE(ret, FUTYPE_DRAWINFO);

    calloc_and_check(ret->primitives,
                     (nn ? nn : FUTER_INITIAL_DRAWABLES),
                     sizeof(futer_generic *));
    ret->aprimitives = (nn ? nn : FUTER_INITIAL_DRAWABLES);

    return ret;
}

void futer_drawinfo_stroy(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    free(fdip->primitives);
    free(fdip);
}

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
    size_t nn;

    nn = n;

    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_drawinfo_clear_primitives(fdip);

    reallocarray_and_check(fdip->primitives,
                           nn ? nn : FUTER_INITIAL_DRAWABLES,
                           sizeof(futer_generic *));
    fdip->aprimitives = nn ? nn : FUTER_INITIAL_DRAWABLES;

    futer_drawinfo_clear_primitives(fdip);
}
