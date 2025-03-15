#pragma once

#include "futypes.h"

typedef enum futer_primitive_transmogrifier_type {
    FUTER_PRIMITIVE_TRANSMOGRIFIER_PRINT,
    FUTER_PRIMITIVE_TRANSMOGRIFIER_OFFSET,
    FUTER_PRIMITIVE_TRANSMOGRIFIER_RANDOM,
    FUTER_PRIMITIVE_TRANSMOGRIFIER_UINT8_LUT,
    FUTER_PRIMITIVE_TRANSMOGRIFIER_INT16_LUT,
    FUTER_PRIMITIVE_TRANSMOGRIFIER_INT32_LUT,
} futer_primitive_transmogrifier_type_t;

typedef struct futer_primitive_transmogrifier_args {
    futer_primitive_transmogrifier_type_t type;

    union {
        int16_t xoff;
        futer_uint8_lut_state *xlut8;
        futer_int16_lut_state *xlut16;
        futer_int32_lut_state *xlut32;
    };
    union {
        int16_t yoff;
        futer_uint8_lut_state *ylut8;
        futer_int16_lut_state *ylut16;
        futer_int32_lut_state *ylut32;
    };
} futer_primitive_transmogrifier_args_t;

typedef struct futer_primitive_transmogrifier_chain
    futer_primitive_transmogrifier_chain_t;

/* this defines futer_primitive_transmogrifier_func_t */
typedef futer_primitive_transmogrifier_chain_t
    *(*futer_primitive_transmogrifier_func_t)(futer_primitive_transmogrifier_chain_t *, futer_primitive_transmogrifier_args_t *);

typedef struct futer_primitive_transmogrifier_vtable {
    futer_primitive_transmogrifier_func_t print;
    futer_primitive_transmogrifier_func_t offset;
    futer_primitive_transmogrifier_func_t random;
    futer_primitive_transmogrifier_func_t uint8_lut;
    futer_primitive_transmogrifier_func_t int16_lut;
    futer_primitive_transmogrifier_func_t int32_lut;
} futer_primitive_transmogrifier_vtable_t;

typedef struct futer_primitive_transmogrifier_chain {
    futer_primitive_transmogrifier_type_t **argp;
    uint8_t ntransmogrifiers;

    futer_primitives_t *primitives;

    const futer_primitive_transmogrifier_vtable_t *v;
} futer_primitive_transmogrifier_chain_t;
