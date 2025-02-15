#include "utterance.h"

ubject *u_swap(void) {
    ubject *up, *vp;

    up = stakpop();
    vp = stakpop();
    stakpush(up);

    return vp;
}

