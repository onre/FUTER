#include "futer.h"
#include "futypes.h"
#include "fucros.h"

#include "transmogrify.h"

#define NPOINTS 10

static futer_transmogrifier_chain_t *chain_add(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_args_t *argsp
);
static futer_transmogrifier_chain_t *chain_del(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_args_t *argsp
);
static futer_transmogrifier_chain_t *chain_set_input(
    futer_transmogrifier_chain_t *chainp, futer_primitives_t *input
);
static void chain_destroy(futer_transmogrifier_chain_t *chainp);
static futer_transmogrifier_chain_t *
chain_run(futer_transmogrifier_chain_t *chainp);

static futer_transmogrifier_chain_t *scale_transmogrifier(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_arg_t scale_x,
    futer_transmogrifier_arg_t scale_y
) {
    futer_polysegment_t *polysegp;
    futer_polyline_t *polylinep;
    futer_polyrect_t *polyrectp;
    futer_copyarea_t *copyareap;
    futyped *primitivep;

    C();

    if (!scale_x.scale) NOPE("scale 0");
    if (!scale_y.scale) NOPE("scale 0");

#ifdef FUTER_DEBUG_XMOG
    debugprintf(
        D_XMOG "scaling x to %d %, y to %d %\n",
        (FUTER_BASE_SCALE_FACTOR * 100) / scale_x.scale,
        (FUTER_BASE_SCALE_FACTOR * 100) / scale_y.scale
    );
#endif

#define XSCALE(__x)                               \
    __x = __x * (int32_t) FUTER_BASE_SCALE_FACTOR \
          / (int32_t) scale_x.scale
#define YSCALE(__y)                               \
    __y = __y * (int32_t) FUTER_BASE_SCALE_FACTOR \
          / (int32_t) scale_y.scale

    for (int i = 0; i < chainp->input->nprimitives; i++) {
        primitivep = (futyped *) chainp->input->primitives[i];
        switch (primitivep->futype) {
        case FUTYPE_POLYLINE:
        case FUTYPE_POLYFILL:
            polylinep = (futer_polyline_t *) primitivep;
            for (int j = 0; j < polylinep->npoints; j++) {
                XSCALE(polylinep->points[j]->x);
                YSCALE(polylinep->points[j]->y);
            }
            break;
        case FUTYPE_POLYRECT:
            polyrectp = (futer_polyrect_t *) primitivep;
            for (int j = 0; j < polyrectp->nrects; j++) {
                XSCALE(polyrectp->rects[j]->x);
                YSCALE(polyrectp->rects[j]->y);
                XSCALE(polyrectp->rects[j]->width);
                YSCALE(polyrectp->rects[j]->height);
            }
            break;
        case FUTYPE_POLYSEGMENT:
            polysegp = (futer_polysegment_t *) primitivep;
            for (int j = 0; j < polysegp->nsegments; j++) {
                XSCALE(polysegp->segments[j]->x1);
                YSCALE(polysegp->segments[j]->y1);
                XSCALE(polysegp->segments[j]->x2);
                YSCALE(polysegp->segments[j]->y2);
            }
            break;
        case FUTYPE_COPYAREA:
            copyareap = (futer_copyarea_t *) primitivep;
            XSCALE(copyareap->srcx);
            YSCALE(copyareap->srcy);
            XSCALE(copyareap->dstx);
            YSCALE(copyareap->dsty);
            XSCALE(copyareap->width);
            YSCALE(copyareap->height);
            break;
        default:
            break;
        }
    }

    return chainp;
}



static futer_transmogrifier_chain_t *offset_transmogrifier(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_arg_t offset_x,
    futer_transmogrifier_arg_t offset_y
) {
    futer_polysegment_t *polysegp;
    futer_polyline_t *polylinep;
    futer_polyrect_t *polyrectp;
    futer_copyarea_t *copyareap;
    futyped *primitivep;

#ifdef FUTER_DEBUG_XMOG
    debugprintf(
        D_XMOG "offsetting %d %d\n", offset_x.offset, offset_y.offset
    );
#endif

    for (int i = 0; i < chainp->input->nprimitives; i++) {
        primitivep = (futyped *) chainp->input->primitives[i];
        switch (primitivep->futype) {
        case FUTYPE_POLYLINE:
        case FUTYPE_POLYFILL:
            polylinep = (futer_polyline_t *) primitivep;
            for (int j = 0; j < polylinep->npoints; j++) {
                polylinep->points[j]->x += offset_x.offset;
                polylinep->points[j]->y += offset_y.offset;
            }
            break;
        case FUTYPE_POLYRECT:
            polyrectp = (futer_polyrect_t *) primitivep;
            for (int j = 0; j < polyrectp->nrects; j++) {
                polyrectp->rects[j]->x += offset_x.offset;
                polyrectp->rects[j]->y += offset_y.offset;
            }
            break;
        case FUTYPE_POLYSEGMENT:
            polysegp = (futer_polysegment_t *) primitivep;
            for (int j = 0; j < polysegp->nsegments; j++) {
                polysegp->segments[j]->x1 += offset_x.offset;
                polysegp->segments[j]->y1 += offset_y.offset;
                polysegp->segments[j]->x2 += offset_x.offset;
                polysegp->segments[j]->y2 += offset_y.offset;
            }
            break;
        case FUTYPE_COPYAREA:
            copyareap = (futer_copyarea_t *) primitivep;
            copyareap->dstx += offset_x.offset;
            copyareap->dsty += offset_y.offset;
            break;
        default:
            break;
        }
    }

    return chainp;
}

static futer_transmogrifier_chain_t *print_transmogrifier(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_arg_t arg1, futer_transmogrifier_arg_t arg2

) {
    futer_polysegment_t *polysegp;
    futer_polyline_t *polylinep;
    futer_polyfill_t *polyfillp;
    futer_polyrect_t *polyrectp;
    futer_copyarea_t *copyareap;
    futyped *primitivep;

    for (int i = 0; i < chainp->input->nprimitives; i++) {
        primitivep = (futyped *) chainp->input->primitives[i];

        switch (primitivep->futype) {
        case FUTYPE_POLYLINE:
            polylinep = (futer_polyline_t *) primitivep;
            eprintf(" -- polyline, %ld points\n", polylinep->npoints);
            for (int j = 0; j < polylinep->npoints; j++)
                eprintf(
                    "    point %4d: x %4d y %4d\n",
                    j,
                    polylinep->points[j]->x,
                    polylinep->points[j]->y
                );
            break;
        case FUTYPE_POLYFILL:
            polyfillp = (futer_polyfill_t *) primitivep;
            eprintf(" -- polyfill, %ld points\n", polyfillp->npoints);
            for (int j = 0; j < polyfillp->npoints; j++)
                eprintf(
                    "    point %4d: x %4d y %4d\n",
                    j,
                    polyfillp->points[j]->x,
                    polyfillp->points[j]->y
                );
            break;
        case FUTYPE_POLYRECT:
            polyrectp = (futer_polyrect_t *) primitivep;
            eprintf(" -- polyrect, %ld rects\n", polyrectp->nrects);
            for (int j = 0; j < polyrectp->nrects; j++)
                eprintf(
                    "    rect %4d: x %4d y %4d, width %4d height %4d\n",
                    j,
                    polyrectp->rects[j]->x,
                    polyrectp->rects[j]->y,
                    polyrectp->rects[j]->width,
                    polyrectp->rects[j]->height
                );
            break;
        case FUTYPE_POLYSEGMENT:
            polysegp = (futer_polysegment_t *) primitivep;
            eprintf(
                " -- polysegment, %ld segments\n", polysegp->nsegments
            );
            for (int j = 0; j < polysegp->nsegments; j++)
                eprintf(
                    "    segment %4d: x1 %4d y1 %4d x2 %4d y2 %4d\n",
                    j,
                    polysegp->segments[j]->x1,
                    polysegp->segments[j]->y1,
                    polysegp->segments[j]->x2,
                    polysegp->segments[j]->y2
                );
            break;
        case FUTYPE_COPYAREA:
            copyareap = (futer_copyarea_t *) primitivep;
            eprintf(
                " -- area copy op, src x %4d y %4d, dst x %4d y %4d, width %4d height %4d\n",
                copyareap->srcx,
                copyareap->srcy,
                copyareap->dstx,
                copyareap->dsty,
                copyareap->width,
                copyareap->height
            );
            break;
        default:
            eprintf(" -- unknown primitive type\n");
            break;
        }
    }

    return chainp;
}

static futer_transmogrifier_chain_t *random_transmogrifier(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_arg_t arg1, futer_transmogrifier_arg_t arg2
) {
    futer_polysegment_t *polysegp;
    futer_polyline_t *polylinep;
    futer_polyfill_t *polyfillp;
    futer_polyrect_t *polyrectp;
    futer_copyarea_t *copyareap;
    futer_primitives_t *tmp;
    futyped *primitivep;

    srandom(time(NULL));

    for (int i = 0; i < chainp->input->nprimitives; i++) {
        primitivep = (futyped *) chainp->input->primitives[i];

        switch (primitivep->futype) {
        case FUTYPE_POLYLINE:
        case FUTYPE_POLYFILL:
            polylinep = (futer_polyline_t *) primitivep;
            for (int j = 0; j < polylinep->npoints; j++) {
                polylinep->points[j]->x = random();
                polylinep->points[j]->y = random();
            }
            break;
        case FUTYPE_POLYRECT:
            polyrectp = (futer_polyrect_t *) primitivep;
            for (int j = 0; j < polyrectp->nrects; j++) {
                polyrectp->rects[j]->x = random();
                polyrectp->rects[j]->y = random();
            }
            break;
        case FUTYPE_POLYSEGMENT:
            polysegp = (futer_polysegment_t *) primitivep;
            for (int j = 0; j < polysegp->nsegments; j++) {
                polysegp->segments[j]->x1 = random();
                polysegp->segments[j]->y1 = random();
                polysegp->segments[j]->x2 = random();
                polysegp->segments[j]->y2 = random();
            }
            break;
        case FUTYPE_COPYAREA:
        default:
            continue;
        }
    }

    return chainp;
}

/* destroy the chain and free all resources except input. */
static futer_transmogrifier_chain_t *destroy_transmogrifier(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_arg_t arg1, futer_transmogrifier_arg_t arg2
) {
    chainp->f->destroy(chainp);
    return NULL;
}

static const futer_transmogrifier_vtable_t
    _global_transmogrifier_vtable = {
        .destroy = destroy_transmogrifier,
        .print   = print_transmogrifier,
        .offset  = offset_transmogrifier,
        .random  = random_transmogrifier,
        .scale   = scale_transmogrifier,
};

static const futer_transmogrifier_chain_vtable_t
    _global_transmogrifier_chain_vtable = {
        .set_input = chain_set_input,
        .run       = chain_run,
        .destroy   = chain_destroy,
        .add       = chain_add,
        .del       = chain_del
};

static futer_transmogrifier_chain_t *chain_set_input(
    futer_transmogrifier_chain_t *chainp, futer_primitives_t *input
) {
    FUCHECK(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);

    if (!input) {
        debugprintf(D_XMOG "input set to NULL\n");
    }

    chainp->input = input;

    return chainp;
}

futer_transmogrifier_args_t *futer_transmogrifier_args_new(
    futer_transmogrifier_type_t type, futer_transmogrifier_arg_t arg1,
    futer_transmogrifier_arg_t arg2
) {
    futer_transmogrifier_args_t *argsp;

    calloc_and_check(argsp, 1, sizeof(futer_transmogrifier_args_t));

    OF_FUTYPE(argsp, FUTYPE_TRANSMOGRIFIER_ARGS);

    argsp->type = type;
    argsp->arg1 = arg1;
    argsp->arg2 = arg2;

    return argsp;
}

futer_transmogrifier_chain_t *
futer_transmogrifier_chain_new(futer_transmogrifier_args_t *argsp) {
    futer_transmogrifier_chain_t *chainp;

    calloc_and_check(chainp, 1, sizeof(futer_transmogrifier_chain_t));

    ONE_OF_FUTYPE(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);

    TAILQ_INIT(&chainp->args_head);

    chainp->f       = &_global_transmogrifier_chain_vtable;

    chainp->mogrify = &_global_transmogrifier_vtable;

    if (argsp) {
        FUCHECK(argsp, FUTYPE_TRANSMOGRIFIER_ARGS);
        chainp->f->add(chainp, argsp);
    }

    return chainp;
}

static futer_transmogrifier_chain_t *chain_add(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_args_t *argsp
) {

    FUCHECK(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);
    FUCHECK(argsp, FUTYPE_TRANSMOGRIFIER_ARGS);

    TAILQ_INSERT_TAIL(&chainp->args_head, argsp, args);

    return chainp;
}

static futer_transmogrifier_chain_t *chain_del(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_args_t *argsp
) {

    FUCHECK(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);
    FUCHECK(argsp, FUTYPE_TRANSMOGRIFIER_ARGS);

    TAILQ_REMOVE(&chainp->args_head, argsp, args);

    return chainp;
}

static void chain_destroy(futer_transmogrifier_chain_t *chainp) {
    futer_transmogrifier_args_t *argsp;

    FUCHECK(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);

    while ((argsp = TAILQ_FIRST(&chainp->args_head)) != NULL) {
        TAILQ_REMOVE(
            &chainp->args_head, TAILQ_FIRST(&chainp->args_head), args
        );
        free(argsp);
    }
    free(chainp);
}

static futer_transmogrifier_chain_t *
chain_run(futer_transmogrifier_chain_t *chainp) {
    futer_transmogrifier_args_t *argsp;

    FUCHECK(chainp, FUTYPE_TRANSMOGRIFIER_CHAIN);

    if (!chainp->input) {
        debugprintf(D_XMOG "input == NULL\n");
        return chainp;
    }

    TAILQ_FOREACH(argsp, &chainp->args_head, args) {
        switch (argsp->type) {
        case FUTER_TRANSMOGRIFIER_PRINT:
            chainp->mogrify->print(chainp, argsp->arg1, argsp->arg2);
            break;
        case FUTER_TRANSMOGRIFIER_OFFSET:
            chainp->mogrify->offset(chainp, argsp->arg1, argsp->arg2);
            break;
        case FUTER_TRANSMOGRIFIER_SCALE:
            chainp->mogrify->scale(chainp, argsp->arg1, argsp->arg2);
            break;
        default:
            debugprintf(D_PLZ
                        "this transmogrification is not supported yet\n"
            );
            break;
        };
    }
    return chainp;
}
