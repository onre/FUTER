#include "utterance.h"

ubject *u_lt(void) {
    return (uarg[1]->val(uarg[1]) < uarg[0]->val(uarg[0])) ? &uis
                                                           : &uisnt;
}

ubject *u_gt(void) {
    return (uarg[1]->val(uarg[1]) > uarg[0]->val(uarg[0])) ? &uis
                                                           : &uisnt;
}

ubject *u_eq(void) {
    return (uarg[1]->val(uarg[1]) == uarg[0]->val(uarg[0])) ? &uis
                                                            : &uisnt;
}

