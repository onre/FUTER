#include "utterance.h"

ubject *u_duplicate(void) {
    ubject *up;

    up = uarg[0]->copy(uarg[0]);
    return up;
}
