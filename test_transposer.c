#include "futer.h"
#include "futypes.h"
#include "fucros.h"

#include "transmogrify.h"

#define NPOINTS 10

futer_primitive_transmogrifier_chain_t *
offset_transmogrifier(futer_primitive_transmogrifier_chain_t *, futer_primitive_transmogrifier_args_t *);
futer_primitive_transmogrifier_chain_t *
print_transmogrifier(futer_primitive_transmogrifier_chain_t *, futer_primitive_transmogrifier_args_t *);
futer_primitive_transmogrifier_chain_t *
random_transmogrifier(futer_primitive_transmogrifier_chain_t *, futer_primitive_transmogrifier_args_t *);

const futer_primitive_transmogrifier_vtable_t global_vtable = {
    .print  = print_transmogrifier,
    .offset = offset_transmogrifier,
    .random = random_transmogrifier
};

futer_primitive_transmogrifier_chain_t *offset_transmogrifier(
    futer_primitive_transmogrifier_chain_t *chainp,
    futer_primitive_transmogrifier_args_t *argp
) {
    for (int i = 0; i < chainp->npoints; i++) {
        chainp->points[i]->x += argp->xoff;
        chainp->points[i]->y += argp->yoff;
    }

    return chainp;
}

futer_primitive_transmogrifier_chain_t *print_transmogrifier(
    futer_primitive_transmogrifier_chain_t *chainp,
    futer_primitive_transmogrifier_args_t *argp
) {
    for (int i = 0; i < chainp->npoints; i++)
        printf(
            "%8d: %8d, %8d\n",
            i,
            chainp->points[i]->x,
            chainp->points[i]->y
        );

    return chainp;
}

futer_primitive_transmogrifier_chain_t *random_transmogrifier(
    futer_primitive_transmogrifier_chain_t *chainp,
    futer_primitive_transmogrifier_args_t *argp
) {
    srandom(time(NULL));
    for (int i = 0; i < chainp->npoints; i++) {
        chainp->points[i]->x = random();
        chainp->points[i]->y = random();
    }

    return chainp;
}

futer_primitive_transmogrifier_chain_t *
transmogrifier_chain_new(futer_point **points, uint32_t npoints) {
    futer_primitive_transmogrifier_chain_t *chainp;

    calloc_and_check(
        chainp, 1, sizeof(futer_primitive_transmogrifier_chain_t)
    );

    chainp->points  = points;
    chainp->npoints = npoints;

    chainp->v       = &global_vtable;

    return chainp;
}

int main(int argc, char **argv) {
    futer_primitive_transmogrifier_chain_t *chainp;
    futer_primitive_transmogrifier_args_t cargs;
    futer_point **points;

    calloc_and_check(points, NPOINTS, sizeof(futer_point *));
    for (int i = 0; i < NPOINTS; i++)
        calloc_and_check(points[i], 1, sizeof(futer_point));

    memset(&cargs, 0, sizeof(futer_primitive_transmogrifier_args_t));

    cargs.xoff = 30;
    cargs.yoff = -44;

    chainp     = transmogrifier_chain_new(points, NPOINTS);
    chainp->v->random(chainp, &cargs)
        ->v->print(chainp, &cargs)
        ->v->offset(chainp, &cargs)
        ->v->print(chainp, &cargs);
}
