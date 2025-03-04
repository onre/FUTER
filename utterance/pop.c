#include "utterance.h"

ubject *u_pop(void) {
    if (u_state.mode == U_M_REPL && u_state.verbose > U_V_TERSE) {
        eprintf("!    ");
        uidentify(uarg[0]);
        eprintf("\n");
    }

    ubj_deuarg(stakpop(), 0);

    return NULL;
}

