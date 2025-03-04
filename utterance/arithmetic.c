#include "utterance.h"

ubject *u_plus(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) + uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_minus(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) - uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_multiply(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[0]->val(uarg[0]) * uarg[1]->val(uarg[1]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_divide(void) {
    ubject *up;
    long l;

    if (!uarg[0]->val(uarg[0]))
        return &udivby0;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) / uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

ubject *u_modulo(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    if (!uarg[1]->val(uarg[1]) || !uarg[0]->val(uarg[0]))
        l = 0;
    else
        l = uarg[1]->val(uarg[1]) % uarg[0]->val(uarg[0]);

    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(stakpop(), 0);
    ubj_deuarg(stakpop(), 1);

    return up;
}

