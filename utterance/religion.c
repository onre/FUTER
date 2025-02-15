#include "utterance.h"

ubject *u_baptize(void) {
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);
    up   = uarg[1]->copy(uarg[1]);

    if (uhast_set(god, keyp, up, sizeof(ubject)) != UHAST_OK)
        return &ufail;

    return NULL;
}

ubject *u_apostatize(void) {
    uhastent *entp;
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);

    if (uhast_got(god, keyp) != UHAST_OK)
        return &unotfound;

    entp = uhast_get(god, keyp);

    stakpush(((ubject *) entp->data)->copy((ubject *) entp->data));

    uhast_clear_entry(entp);

    up = stakpop();

    return up;
}

ubject *u_pray(void) {
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);

    if (uhast_got(god, keyp) != UHAST_OK)
        return &unotfound;

    up = stakpop();
    stakpush((ubject *) uhast_get(god, keyp)->data);

    return up;
}

