#include "futer.h"
#include "futypes.h"
#include "fucros.h"


futer_state_t *futer_state_new(void) {
    futer_state_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_state_t));

    ONE_OF_FUTYPE(ret, FUTYPE_STATE);

    return ret;
}
