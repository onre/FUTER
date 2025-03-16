#pragma once

#include "futypes.h"
#include "queue.h"

#define MOGRIFY(_f, _1, _2)                \
    mogrify->_f(                           \
        chainp,                            \
        (futer_transmogrifier_arg_t) (_1), \
        (futer_transmogrifier_arg_t) (_2)  \
    )

#define DESTROY()                         \
    mogrify->destroy(                     \
        chainp,                           \
        (futer_transmogrifier_arg_t) (0), \
        (futer_transmogrifier_arg_t) (0)  \
    )

typedef enum futer_transmogrifier_type {
    FUTER_TRANSMOGRIFIER_PRINT,
    FUTER_TRANSMOGRIFIER_OFFSET,
    FUTER_TRANSMOGRIFIER_RANDOM,
    FUTER_TRANSMOGRIFIER_SCALE,
    FUTER_TRANSMOGRIFIER_UINT8_LUT,
    FUTER_TRANSMOGRIFIER_INT16_LUT,
    FUTER_TRANSMOGRIFIER_INT32_LUT,
} futer_transmogrifier_type_t;

typedef union futer_transmogrifier_arg {
    int32_t offset;
    futer_scale_factor_t scale;
    futer_uint8_lut_state *lut8;
    futer_int16_lut_state *lut16;
    futer_int32_lut_state *lut32;
} futer_transmogrifier_arg_t;

typedef struct futer_transmogrifier_args {
    futer_transmogrifier_type_t type;

    futer_transmogrifier_arg_t arg1;
    futer_transmogrifier_arg_t arg2;

    TAILQ_ENTRY(futer_transmogrifier_args) args;
} futer_transmogrifier_args_t;

typedef struct futer_transmogrifier_chain futer_transmogrifier_chain_t;

/* this defines futer_transmogrifier_func_t */
typedef futer_transmogrifier_chain_t *(*futer_transmogrifier_func_t)(
    futer_transmogrifier_chain_t *, futer_transmogrifier_arg_t,
    futer_transmogrifier_arg_t
);

typedef struct futer_transmogrifier_vtable {
    futer_transmogrifier_func_t destroy;
    futer_transmogrifier_func_t print;
    futer_transmogrifier_func_t offset;
    futer_transmogrifier_func_t scale;
    futer_transmogrifier_func_t random;
    futer_transmogrifier_func_t uint8_lut;
    futer_transmogrifier_func_t int16_lut;
    futer_transmogrifier_func_t int32_lut;
} futer_transmogrifier_vtable_t;

TAILQ_HEAD(futer_transmogrifier_args_head, futer_transmogrifier_args);

typedef struct futer_transmogrifier_chain_vtable {
    futer_transmogrifier_chain_t
        *(*run)(futer_transmogrifier_chain_t *);
    futer_transmogrifier_chain_t
        *(*set_input)(futer_transmogrifier_chain_t *, futer_primitives_t *);
    futer_transmogrifier_chain_t *(*add)(
        futer_transmogrifier_chain_t *, futer_transmogrifier_type_t,
        futer_transmogrifier_arg_t, futer_transmogrifier_arg_t
    );
    void (*destroy)(futer_transmogrifier_chain_t *);
} futer_transmogrifier_chain_vtable_t;

typedef struct futer_transmogrifier_chain {
    FU_IDENTIFIABLE;
    struct futer_transmogrifier_args_head args_head;

    futer_primitives_t *input;

    const futer_transmogrifier_vtable_t *mogrify;
    const futer_transmogrifier_chain_vtable_t *f;
} futer_transmogrifier_chain_t;

futer_transmogrifier_chain_t *
futer_transmogrifier_chain_new(futer_primitives_t *input);

futer_transmogrifier_chain_t *futer_transmogrifier_chain_add(
    futer_transmogrifier_chain_t *chainp,
    futer_transmogrifier_type_t type, futer_transmogrifier_arg_t arg1,
    futer_transmogrifier_arg_t arg2
);
void futer_transmogrifier_chain_destroy(
    futer_transmogrifier_chain_t *chainp
);
futer_transmogrifier_chain_t *
futer_transmogrifier_chain_run(futer_transmogrifier_chain_t *chainp);
