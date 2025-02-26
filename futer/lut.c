#include "futer.h"
#include "../flucky-luke.h"
#include "lut.h"

static futer_uint8_lut_state *uint8luts[0x100];

void *futer_lut_manager(uint8_t width, uint8_t factor) {
    if (width == 1) {
        if (!uint8luts[factor]) {
            uint8luts[factor] = futer_uint8_lut_init(factor);
            dprintf(D_HMM
                    "uint8_t LUT for factor %hhu initialized" D_ENDHMM,
                    factor);
            /*             futer_uint8_lut_print(uint8luts[factor]); */
        }
        return uint8luts[factor];
    }

    dprintf(D_PLZ "what a thing to ask for...\n");
    return NULL;
}

futer_uint8_lut_state *futer_uint8_lut_init(uint8_t factor) {
    futer_uint8_lut_state *state;
    uint32_t b;

    b = (uint32_t) factor;

    calloc_and_check(state, 1, sizeof *state);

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
    if (!state)
        return;

    dprintf(D_HMM "uint8 lut, factor %u (0x%02x)" D_ENDHMM,
            state->factor, state->factor);
    n = 0;
    dprintf(D_HMM);
    for (uint8_t i = 0; i < 0xFF; i++) {
        dprintf("%3u: %3hhu  ", i, state->values[i]);
        if (n == 3) {
            dprintf(D_ENDHMM D_HMM);
            n = 0;
        } else
            n++;
    }
    dprintf("\n");
}
