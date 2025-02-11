#include "flucky-luke.h"

#include "mem.h"
#include "ubject.h"
#include "uhast.h"
#include "u.h"
#include "ustat.h"

ubjtype *STRING;
ubjtype *INTEGER;
ubjtype *STATE;
ubjtype *UFRAME;
ubjtype *UTTERANCE;

/**
 * the ur-ubjtype and the ururbject.
 */
ubjtype *urtype;
ubject *ururbject;

ubject USTATES;

static ubject **urbjects;
static int nurbjects;

ubjtype **ubjtypes;
int nubjtypes;

static unteger urzero = 0;
static unteger urone  = 1;

static int ustate;

static symtabent **symtab;

static ubject *(*urmeths[26])(ubject *me) = {
    0, 0, 0, 0, 0, 0,     0, 0, methi, 0, 0, 0, 0,
    0, 0, 0, 0, 0, meths, 0, 0, 0,     0, 0, 0, 0};

void ubjstats(void) {
    eprintf(":> UBJECTS\n");
    for (int i = 0; i < nubjtypes; i++)
        eprintf(":> %8ld %ss\n", ubjtypes[i]->n, ubjtypes[i]->name);
}

ubject *ubstantiate(ubjtype *type, void *val, unteger len) {
    ubject *ubp;

    ustats.ubstantiations++;

    ustate |= USTATE_UBSTANTIATING;

    ubp       = type->urbject->copy(type->urbject);
    ubp->n    = type->n;
    ubp->refs = 0;

    type->n++;

    if (val) {
        if (len)
            ubp->setlen(ubp, len);
        ubp->assign(ubp, val);
    }

    ustate &= ~USTATE_UBSTANTIATING;

    return ubp;
}

ubject *ubjectreg(ubjtype *ubjspec) {
    ustate |= USTATE_UBJTYPING;
    ubjtypes[nubjtypes++] = ubjspec;

    ubjspec->n            = 0;

    if (ustate & USTATE_NO_URURBJECT)
        ubjspec->urbject = calloc(1, sizeof(ubject));
    else
        ubjspec->urbject = ururbject->copy(ururbject);

    ubjspec->urbject->type = ubjspec;

    ustate &= ~USTATE_UBJTYPING;
    return ubjspec->urbject;
}

/**
 * ur* and noop* are meant to be generic, ur being the generally
 * functional one, noop being the other one.
 */

struct ubject *uraddmeth(struct ubject *me, char *name, numethp meth) {
    unteger ret;


    ret = uhast_set(me->numeths, name, meth, sizeof(numethp));
    return (ret == UHAST_OK) ? &uwin : &ufail;
}

struct ubject *urcallmeth(struct ubject *me, char *name) {
    uhastent *entp;
    numethp meth;

    if (uhast_got(me->numeths, name) == UHAST_NOT_FOUND)
        return &unotfound;

    entp = uhast_get(me->numeths, name);
    memcpy(&meth, entp->data, entp->len);

    if (meth)
        return meth(me);

    return &ufail;
}

unteger urgetlen(ubject *me) { return me->len; }
void ursetlen(ubject *me, unteger len) { me->len = len; }

char *urstr_v(ubject *me) {
    if (!me->_str)
        if (asprintf(&me->_str, "%ld", me->val(me)) == -1)
            NOPE("urstr_v: asprintf() fail");
    return me->_str;
}

char *urstr_s(ubject *me) {
    if (!me->_str)
        me->_str = me->strp;
    return me->_str;
}

char *urpretty_v(ubject *me) {
    if (!me->_pretty)
        if (asprintf(&me->_pretty, me->type->fmt, me->val(me)) == -1)
            NOPE("urpretty_v: asprintf() fail");
    return me->_pretty;
}

char *urpretty_s(ubject *me) {
    if (!me->_pretty)
        if (asprintf(&me->_pretty, me->type->fmt, me->strp) == -1)
            NOPE("urpretty_v: asprintf() fail");
    return me->_pretty;
}

ubject *urcopy(ubject *me) {
    ubject *nume;

    nume = calloc(1, sizeof(ubject));
    memcpy(nume, me, sizeof(ubject));

    return nume;
}

ubject *urcall(ubject *me, char name) {
    int methi;

    methi = toupper(name) - 0x41; /* a -> A -> 0, b -> B -> 1 etc ... */

    if (me->meths[methi])
        return me->meths[methi](me);
    else
        return &unotfound;
}

ubject *methi(ubject *me) {
    unteger l;
    C();
    l = me->val(me);
    return ubstantiate(INTEGER, &l, 0);
}

ubject *meths(ubject *me) {
    char **strp;
    unteger l;

    C();

    strp = calloc(1, sizeof(char **));

    l    = asprintf(strp, me->type->fmt, me->val(me));
    if (l != -1)
        return ubstantiate(STRING, *strp, ++l);
    else
        NOPE("meths fail: %s\n", *strp);
}

/**
 * used as doit() noop.
 */
ubject *urlazy(ubject *me) { return me; }

ubject *urdebug(ubject *me) {
    eprintf("%s:%ld called\n");
    return me;
}

int urassign(ubject *me, void *val) {
    me->avoid = calloc(1, me->len);
    memcpy(me->avoid, val, me->len);
    return 0;
}

int urimmassign(struct ubject *me, void *val) {
    if (!(ustate & USTATE_UBSTANTIATING))
        return UBJECT_IMMUTABLE;
    return urassign(me, val);
}

void urstroy(ubject *me) {
    ustats.stroys++;
    if (me->avoid && me->type != INTEGER)
        free(me->avoid);
    free(me);
}

void urimmstroy(ubject *me) { return; }

void noopsetlen(ubject *me, unteger len) { return; }
void noopstroy(ubject *me) { return; }

/**
 * integer type.
 */

int integer_assign(ubject *me, void *val) {
    me->integer = *((unteger *) val);
    return 0;
}

unteger integer_val(ubject *me) { return me->integer; }

void integer_init(void) {
    ubjtype *integer;
    ubject *ur;

    integer       = calloc(1, sizeof(ubjtype));
    integer->name = "integer";
    integer->desc = "64 bit signed integer";
    integer->fmt  = "%ld";

    ur            = ubjectreg(integer);

    ur->str       = urstr_v;
    ur->pretty    = urpretty_v;
    ur->val       = integer_val;
    ur->len       = sizeof(unteger);
    ur->setlen    = noopsetlen;
    ur->assign    = integer_assign;

    ur->assign(integer->urbject, &urzero);

    INTEGER = integer;
}

/**
 * string type.
 */

unteger string_val(struct ubject *me) { return uhast_hash(me->strp); }

void string_init(void) {
    ubjtype *string;
    ubject *ur;

    string       = calloc(1, sizeof(ubjtype));
    string->name = "string";
    string->desc = "a finite octet sequence";
    string->fmt  = "\"%s\"";

    ur           = ubjectreg(string);

    ur->val      = string_val;

    ur->setlen(ur, 1);
    ur->assign(ur, "");

    STRING = string;
}

/**
 * uframe type.
 */

unteger uframe_val(ubject *me) {
    if (!me->ufp)
        return -1;
    return me->ufp->n;
}

void uframe_init(void) {
    ubjtype *uframe;
    ubject *ur;

    uframe       = calloc(1, sizeof(ubjtype));
    uframe->name = "uframe";
    uframe->desc = "a u-frame, representing a bygone moment, ready for "
                   "you to enter";
    uframe->fmt  = "**%ld";

    ur           = ubjectreg(uframe);

    ur->str      = urstr_v;
    ur->pretty   = urpretty_v;
    ur->val      = uframe_val;

    ur->setlen(ur, 1);
    ur->assign(ur, "");

    UFRAME = uframe;
}

/**
 * all sorts of states.
 */

unteger state_val(struct ubject *me) { return me->n; }

void state_init(void) {
    ubjtype *state;
    ubject *ur;

    state       = calloc(1, sizeof(ubjtype));
    state->name = "state";
    state->desc = "truth, falsehood, completion ... ";
    state->fmt  = "~%s~";

    ur          = ubjectreg(state);

    ur->len     = 9;
    ur->avoid   = "ur-state";
    ur->assign  = urimmassign;
    ur->val     = state_val;
    ur->stroy   = urimmstroy;

    /* udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof */
    STATE       = state;

    NUSTATE(udone, "finished");
    NUSTATE(uwin, "success");
    NUSTATE(ufail, "failure");
    NUSTATE(ustackover, "stack overflow");
    NUSTATE(ustackunder, "stack underflow");
    NUSTATE(udivby0, "division by zero");
    NUSTATE(uoutof, "out of data");
    NUSTATE(unotfound, "no such thing");
    NUSTATE(usymtabfull, "god's memory is full");
    NUSTATE(ucant, "can't");
    NUSTATE(uis, "is");
    NUSTATE(uisnt, "isn't");
    NUSTATE(ufmt, "bad format");
}

/**
 * just symbol table things.
 */

static void syminit(void) {
    symtab = calloc(SYMS, sizeof(symtabent *));
}

ubject *symget(char *sym) {
    int here = 0;
    for (; here < SYMS; here++)
        if (!strcmp(symtab[here]->name, sym))
            return symtab[here]->up;
    return &unotfound;
}

ubject *symset(char *sym, ubject *up) {
    int here = 0;
    for (; here < SYMS; here++)
        if (!symtab[here])
            return symadd(symtab[here], sym, up);
    return &usymtabfull;
}

ubject *symadd(symtabent *here, char *sym, ubject *up) {
    here       = calloc(1, sizeof(symtabent));
    here->name = strdup(sym);
    here->up   = up;
    return up;
}

/**
 * start the show.
 */

ubject *test(ubject *me) {
    ubject *up;

    eprintf("YEAAAAH\n");

    up = ubstantiate(STRING, "kissa", 6);

    return up;
}

void ubjinit(void) {
    ubjtype *state;
    ubjtype *uframe;

    ustate = USTATE_INIT | USTATE_NO_URURBJECT;

    syminit();

    urbjects     = calloc(UBJTYPES, sizeof(ubject *));
    nurbjects    = 0;

    ubjtypes     = calloc(UBJTYPES, sizeof(ubjtype));
    nubjtypes    = 0;

    urtype       = calloc(1, sizeof(ubjtype));

    urtype->name = "urtype";
    urtype->desc =
        "the ur-type, the origin, the one to which others are compared";
    urtype->fmt = "//~\\%s/~\\\\";

    ururbject   = ubjectreg(urtype);
    memset(ururbject, 0, sizeof(ubject));

    ustate &= ~USTATE_NO_URURBJECT;

    /**
     * THESE ARE THE DEFAULTS FOR ALL NEW UBJECTS OF ANY UBJTYPE.
     */

    ururbject->_pretty = NULL;
    ururbject->_str    = NULL;

    ururbject->assign  = urassign;
    ururbject->str     = urstr_s;
    ururbject->pretty  = urpretty_s;
    ururbject->len     = 0;
    ururbject->setlen  = ursetlen;
    ururbject->getlen  = urgetlen;
    ururbject->stroy   = urstroy;
    ururbject->copy    = urcopy;
    ururbject->call    = urcall;

    for (int i = 0; i < 26; i++)
        if (urmeths[i])
            ururbject->meths[i] = urmeths[i];

    ururbject->numeths  = uhast_init();
    ururbject->addmeth  = uraddmeth;
    ururbject->callmeth = urcallmeth;

    state_init();
    integer_init();
    string_init();
    uframe_init();

    ustate &= ~USTATE_INIT;
}
