#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "flucky-luke.h"
#include "ui.h"
#include "ubject.h"
#include "ustat.h"

ubjectt *STRING;
ubjectt *INTEGER;

ubject udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof;

static ubject **urbjects;
static int nurbjects;

static ubjectt **ubjtypes;
static int nubjtypes;

ubject *ubstantiate(ubjectt *type) {
    ubject *ubp;

    ubp = type->urbject->copy(type->urbject);

    return ubp;
}

ubject *ubjectreg(ubjectt *ubjspec) {
    ubjtypes[nubjtypes++] = ubjspec;

    ubjspec->urbject      = malloc(sizeof(ubject));
    memset(ubjspec->urbject, 0, sizeof(ubject));

    ubjspec->urbject->type = ubjspec;

    return ubjspec->urbject;
}

/**
 * ur* and noop* are meant to be generic, ur being the generally
 * functional one, noop being the other one.
 */

long urgetlen(ubject *me) { return me->len; }
void ursetlen(ubject *me, long len) { me->len = len; }

char *urstr(ubject *me) {
    char **strp;
    int n;

    strp = malloc(sizeof(char **));

    if (asprintf(strp, me->type->fmt, me->val(me)) != -1)
        return *strp;

    free(strp);
    return NULL;
}

void urstroy(ubject *me) {
    if (me->avoid)
        free(me->avoid);
    free(me);
}

void noopsetlen(ubject *me, long len) { return; }
void noopstroy(ubject *me) { return; }

/**
 * integer type.
 */

int integer_assign(ubject *me, void *val) {
    *((long *) me->avoid) = *((long *) val);
    return 0;
}

long integer_val(ubject *me) { return *((long *) me->avoid); }

ubject *integer_copy(ubject *me) {
    ubject *nume;
    long *nuvoid;

    nume   = malloc(sizeof(ubject));
    nuvoid = malloc(sizeof(long));

    memcpy(nume, me, sizeof(ubject));
    memcpy(nuvoid, me->avoid, sizeof(long));
    nume->avoid = nuvoid;

    return nume;
}

void integer_init(void) {
    ubjectt *integer;
    ubject *ur;
    long zero     = 0;

    integer       = malloc(sizeof(ubjectt));
    integer->name = "integer";
    integer->desc = "64 bit signed integer";
    integer->fmt  = "%ld";

    ur            = ubjectreg(integer);

    ur->avoid     = malloc(sizeof(long));
    ur->assign    = integer_assign;
    ur->str       = urstr;
    ur->val       = integer_val;
    ur->len       = sizeof(long);
    ur->getlen    = urgetlen;
    ur->setlen    = noopsetlen;
    ur->stroy     = urstroy;
    ur->copy      = integer_copy;

    ur->assign(integer->urbject, &zero);

    INTEGER = integer;
}

/**
 * string type.
 */

char *string_str(ubject *me) {
    char **retp;
    char *strp;
    int n;

    retp = malloc(sizeof(char **));
    strp = (char *) me->avoid;

    if (asprintf(retp, me->type->fmt, strp) != -1)
        return *retp;

    free(retp);
    return NULL;
}

ubject *string_copy(ubject *me) {
    ubject *nume;

    nume = malloc(sizeof(ubject));
    memcpy(nume, me, sizeof(ubject));

    return nume;
}

int string_assign(ubject *me, void *val) {
    me->avoid = malloc(me->len);
    memcpy(me->avoid, val, me->len);
    return 0;
}

long string_val(struct ubject *me) { return 3; }

void string_init(void) {
    ubjectt *string;
    ubject *ur;
    string_avoid *avoid;

    string       = malloc(sizeof(ubjectt));
    string->name = "string";
    string->desc = "octet sequence of specific length";
    string->fmt  = "%s";

    ur           = ubjectreg(string);

    avoid        = malloc(sizeof(string_avoid));

    ur->avoid    = avoid;
    ur->assign   = string_assign;
    ur->str      = string_str;
    ur->val      = string_val;
    ur->setlen   = ursetlen;
    ur->getlen   = urgetlen;
    ur->stroy    = urstroy;
    ur->copy     = string_copy;

    ur->setlen(ur, 1);
    ur->assign(ur, "");

    STRING = string;
}

/**
 * start the show.
 */

void ubjinit(void) {
    ubjectt *state;
    ubjectt *uframe;

    state       = malloc(sizeof(ubjectt));
    uframe      = malloc(sizeof(ubjectt));

    urbjects    = malloc(sizeof(ubject *) * 1024);
    nurbjects   = 0;

    ubjtypes    = malloc(sizeof(ubjectt) * 1024);
    nubjtypes   = 0;

    state->name = "state";
    state->desc = "true, false ... any state";
    state->fmt  = "=> %s";

    ubjectreg(state);


    uframe->name = "uframe";
    uframe->desc = "a marker to which you can go back";
    uframe->fmt  = "-=>%s<=-";

    ubjectreg(uframe);

    integer_init();
    string_init();
}
