#include "utterance.h"

ubject *u_lshift(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) << uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_rshift(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) >> uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_and(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) & uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_or(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) | uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_neg(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER)
        return &ucant;

    l  = ~uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);

    return up;
}

