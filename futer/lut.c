#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "lut.h"

static futer_uint8_lut_state *uint8scalingluts[0x100];
static futer_int16_lut_state **int16luts;
/* static futer_int32_lut_state **int32luts;*/
static uint16_t nint16luts, aint16luts /* , nint32luts, aint32luts */;

static void *add_int16_lut(futer_int16_lut_state *lut) {
    int t;

    if (nint16luts == aint16luts)
        reallocarray_and_check(
            int16luts,
            (aint16luts += FUTER_INITIAL_ANYTHING),
            sizeof(futer_int16_lut_state *)
        );

    int16luts[nint16luts] = lut;

    t                     = nint16luts;
    nint16luts++;
    return int16luts[t];
}

#if 0
static void *add_int32_lut(futer_int32_lut_state *lut) {
    int t;

    if (nint32luts == aint32luts)
        reallocarray_and_check(int32luts,
                               (aint32luts += FUTER_INITIAL_ANYTHING),
                               sizeof(futer_int32_lut_state *));

    int32luts[nint32luts] = lut;

    t                     = nint32luts;
    nint32luts++;
    return int32luts[t];
}
#endif

void *futer_lut_manager(
    uint8_t width, uint8_t factor, futer_lut_type_enum type
) {
    if (!int16luts) {
        calloc_and_check(
            int16luts,
            FUTER_INITIAL_ANYTHING,
            sizeof(futer_int16_lut_state *)
        );
        aint16luts = FUTER_INITIAL_ANYTHING;
        nint16luts = 0;
    }


    if (type == FUTER_LUT_LIN) {
        if (width == 1) {
            if (!uint8scalingluts[factor]) {
                INCSTAT(luts);
                uint8scalingluts[factor] = futer_uint8_lut_init(factor);
#ifdef FUTER_DEBUG_LUT
                dprintf(
                    D_HMM
                    "uint8_t LUT for factor %hhu initialized" D_ENDHMM,
                    factor
                );
#endif
            } else INCSTAT(cached_luts);

            return uint8scalingluts[factor];
        } else if (width == 2) {
            for (int i = 0; i < nint16luts; i++) {
                if (int16luts[i]->factor == factor) {
                    INCSTAT(cached_luts);
                    return int16luts[i];
                }
            }
            INCSTAT(luts);
#ifdef FUTER_DEBUG_LUT
            dprintf(
                D_HMM
                "int16_t LUT for factor %hhu initialized" D_ENDHMM,
                factor
            );
#endif
            return add_int16_lut(futer_int16_lut_init(factor));
        } else if (width == 4) {
        }
    }

    return NULL;
}

futer_uint8_lut_state *futer_uint8_lut_init(uint8_t factor) {
    futer_uint8_lut_state *state;
    uint32_t b;

    b = (uint32_t) factor;

    calloc_and_check(state, 1, sizeof(futer_uint8_lut_state));

    for (uint8_t i = 0; i < 0xFF; i++) {
        uint32_t a, c;
        a                = (uint32_t) i;
        c                = a * (uint32_t) b / FUTER_BASE_SCALE;
        state->values[i] = (uint8_t) c;
    }

    state->factor = factor;

    return state;
}

void futer_uint8_lut_print(futer_uint8_lut_state *state) {
    int n;
    if (!state) return;

    debugprintf(
        D_HMM "uint8 lut, factor %u (0x%02x)" D_ENDHMM,
        state->factor,
        state->factor
    );
    n = 0;
    debugprintf(D_HMM);
    for (uint8_t i = 0; i < 0xFF; i++) {
        debugprintf("%3u: %3hhu  ", i, state->values[i]);
        if (n == 3) {
            debugprintf(D_ENDHMM D_HMM);
            n = 0;
        } else n++;
    }
    debugprintf("\n");
}

futer_int16_lut_state *futer_int16_lut_init(uint8_t factor) {
    futer_int16_lut_state *state;
    int32_t f;

    calloc_and_check(state, 1, sizeof(futer_int16_lut_state));

    f = (int32_t) factor;

    for (int16_t i = -32768; i < 32767; i++) {
        int32_t a, c;

        a                           = (int32_t) i;
        c                           = a * f / FUTER_OTHER_SCALE;
        state->values[(uint16_t) i] = (int16_t) c;
    }

    state->factor = factor;

    return state;
}
