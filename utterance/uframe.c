#include "utterance.h"

ubject *u_uframe(void) {
    ubject *up;
    uframe *ufp;

    nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp);
    return up;
}
