#include "utterance.h"

ubject *u_pop(void) {
    if (u_state.verbose) {
        eprintf("!    ");
        uidentify(uarg[0]);
        eprintf("\n");
    }

    stakpop();

    return NULL;
}

