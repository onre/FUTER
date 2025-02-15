#include "utterance.h"

ubject *u_enter(void) {
    ubject *up;
    uframe *ufp;
    size_t usz;

    if (uarg[0]->type != UFRAME)
        return &ucant;

    nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp);

    olframe(uarg[0]->uframep);

    return up;
}

