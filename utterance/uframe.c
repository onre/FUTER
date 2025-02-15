#include "utterance.h"

ubject *u_uframe(void) {
    ubject *up;
    uframe *ufp;
    size_t usz;

    nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp);
    return up;
}
