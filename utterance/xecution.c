#include "utterance.h"

ubject *u_x(void) {
    if (uarg[0]->type == UTTERANCE) {
        ubject *up;

        if (nstak() < uarg[0]->utterancep->nargs) {
            return &ustackunder;
        }

        up = uarg[0];
        for (int i = 0; i < up->utterancep->nargs; i++)
            uarg[i] = *(stakp - (i + 2));
        return up->utterancep->doit();
    } else
        return &ucant;
}

ubject *u_xis(void) {
    if (uarg[0]->type != UTTERANCE)
	return &ucant;
    
    if (uarg[1] == &uis) {
        ubject *up;

        if (nstak() < uarg[1]->utterancep->nargs + 1) {
            return &ustackunder;
        }

        up = uarg[0];
        for (int i = 0; i < up->utterancep->nargs; i++)
            uarg[i] = *(stakp - (i + 3));
        return up->utterancep->doit();
    } else
        return NULL;
}
