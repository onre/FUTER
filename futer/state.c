#include "futer.h"
#include "futypes.h"
#include "fucros.h"


futer_state *futer_state_new(void) {
    futer_state *ret;

    calloc_and_check(ret, 1, sizeof(futer_state));

    ONE_OF_FUTYPE(ret, FUTYPE_STATE);

    return ret;
}
