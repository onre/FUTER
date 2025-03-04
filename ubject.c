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

#ifdef U_SIMPLE_SYMTAB
static symtabent **symtab;
#endif

uhast *lessergod;

static ubject *(*urmeths[26])(ubject *me) = {
    0, 0, 0, 0, 0, 0,     0, 0, methi, 0, 0, 0, 0,
    0, 0, 0, 0, 0, meths, 0, 0, 0,     0, 0, 0, 0};

void ubjstats(void) {
    eprintf("\n " U_ATTR_I "ubjects" U_ATTR_NO_I "\n\n");
    for (int i = 0; i < nubjtypes; i++)
        eprintf(" %8ld %ss%s", ubjtypes[i]->n, ubjtypes[i]->name,
                (i && !(i % 3)) ? "\n" : "");
    eprintf("\n");
}

/**
 * return an ubject of the type. optionally assign a value.
 */
ubject *ubstantiate(ubjtype *type, void *val) {
    ubject *ubp;

    ustats.ubstantiations++;

    ustate |= USTATE_UBSTANTIATING;

    ubp       = type->urbject->copy(type->urbject);
    ubp->n    = type->n;
    ubp->refs = 0;

    type->n++;

    type->children[type->n] = ubp;

    ubp->avoid              = calloc(1, type->urbject->len);

    if (val)
        memcpy(ubp->avoid, val, type->urbject->len);

    if (ubp->nu)
        ubp->nu(ubp, val);

    ustate &= ~USTATE_UBSTANTIATING;

    return ubp;
}

/**
 * register an ubject type, add it to urbjects and return a pointer to
 * the ur-bject.
 */
ubject *ubjectreg(ubjtype *ubjspec) {
    ustate |= USTATE_UBJTYPING;
    ubjtypes[nubjtypes++] = ubjspec;

    ubjspec->n            = 0;

    if (ustate & USTATE_NO_URURBJECT)
        ubjspec->urbject = calloc(1, sizeof(ubject));
    else
        ubjspec->urbject = ururbject->copy(ururbject);

    ubjspec->urbject->type = ubjspec;

    if (!ubjspec->children)
        ubjspec->children = calloc(1024, sizeof(ubject *));

    ubjspec->children[0] = ubjspec->urbject;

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
    char **ret;

    ret = calloc(1, sizeof(char *));

    if (!me->_pretty) {
        if (asprintf(ret, me->type->fmt, me->val(me)) == -1)
            NOPE("urpretty_v: asprintf() fail");
    }
    return *ret;
}

char *urpretty_s(ubject *me) {
    char **ret;

    ret = calloc(1, sizeof(char *));

    if (!me->_pretty) {
        if (asprintf(ret, me->type->fmt, me->strp) == -1)
            NOPE("urpretty_v: asprintf() fail");
    }
    return *ret;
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
    return ubstantiate(INTEGER, &l);
}

ubject *meths(ubject *me) {
    char **strp;
    unteger l;

    C();

    strp = calloc(1, sizeof(char **));

    l    = asprintf(strp, me->type->fmt, me->val(me));
    if (l != -1)
        return ubstantiate(STRING, *strp); /* len was ++l */
    else
        NOPE("meths fail: %s\n", *strp);
}

/**
 * used as doit() noop.
 */
ubject *urlazy(ubject *me) { return me; }

ubject *urdebug(ubject *me) {
    /* eprintf("%s:%ld called\n"); */
    return me;
}

void urstroy(ubject *me) {
    ustats.stroys++;
    if (me->_pretty)
        free(me->_pretty);
    if (me->avoid)
        free(me->avoid);
    free(me);
}

void urimmstroy(ubject *me) { return; }

void noopsetlen(ubject *me, unteger len) { return; }
void noopstroy(ubject *me) { return; }

/**
 * integer type.
 */

#if 0
void integer_nu(ubject *me, void *val) {
    me->integer = (unteger *) val;
}
#endif

/**
 * a museum piece of sorts

            unteger v, l, m;
            char *p;
            l           = sizeof(unteger) << !!(v=me->val(me));
            p = l + (me->_pretty = calloc(!!(v=me->val(me)), l + !!l));
	    do me->_pretty[--l] = (v & l) ? 0x31 : 0x30;
		while (l < (v >>= 1));

*/

char *intpretty(ubject *me) {
    if (!me->_pretty) {
        if (INTEGER->fmt == INTEGER->_binfmt) {
            unteger v, l;
            char *p;
            v = me->val(me);
            l = sizeof(unteger) * 8;
            p = calloc(1, l + 1);
            for (int i = 0; i < l; i++)
                p[i] = ((v >> (l - i - 1)) & 1) ? '1' : '0';
            for (int i = 0; i < l; i++)
                if (p[i] == '1') {
                    if (asprintf(&me->_pretty, me->type->fmt, &p[i])
                        == -1) {
                        NOPE("intpretty: asprintf() fail");
                    } else {
                        break;
                    }
                }
            free(p);
        } else {
            if (asprintf(&me->_pretty, me->type->fmt, me->val(me))
                == -1)
                NOPE("intpretty: asprintf() fail");
        }
    }
    return me->_pretty;
}

unteger integer_val(ubject *me) { return *me->integer; }

void integer_init(void) {
    ubjtype *integer;
    ubject *ur;

    integer          = calloc(1, sizeof(ubjtype));
    integer->name    = "integer";
    integer->desc    = "64 bit signed integer";
    integer->_hexfmt = "0x%lx";
    integer->_decfmt = "%ld";
    integer->_binfmt = "0b%s";
    integer->fmt     = integer->_decfmt;

    ur               = ubjectreg(integer);

    ur->str          = urstr_v;
    ur->pretty       = urpretty_v;
    ur->val          = integer_val;
    ur->len          = sizeof(unteger);
    ur->setlen       = noopsetlen;
    ur->integer      = 0;
    ur->nu           = NULL;

    INTEGER          = integer;
}

/**
 * string type.
 */

void string_nu(struct ubject *me, void *avoid) {
    ubjstring *stringp;

    stringp            = avoid;

    me->stringp->bytes = calloc(1, stringp->len);
    memcpy(me->stringp->bytes, stringp->bytes, stringp->len);

    me->strp = me->stringp->bytes;
}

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
    ur->stringp  = NULL;
    ur->len      = sizeof(ubjstring *);
    ur->nu       = string_nu;

    STRING       = string;
}

/**
 * uframe type.
 */

unteger uframe_val(ubject *me) {
    if (!me->uframep)
        return -1;
    return me->uframep->n;
}

void uframe_nu(ubject *me, void *val) {
    me->uframep = calloc(1, sizeof(struct uframe));
    memcpy(me->uframep, val, sizeof(struct uframe));
    free(val);
}

void uframe_init(void) {
    ubjtype *uframe;
    ubject *ur;

    uframe       = calloc(1, sizeof(ubjtype));
    uframe->name = "uframe";
    uframe->desc = "a u-frame, representing a bygone moment, ready for "
                   "you to enter";
    uframe->fmt  = "<>%ld";

    uframe->children = calloc(1024, sizeof(ubject *));

    ur               = ubjectreg(uframe);

    ur->str          = urstr_v;
    ur->pretty       = urpretty_v;
    ur->val          = uframe_val;
    ur->len          = sizeof(struct uframe *);
    ur->nu           = uframe_nu;

    UFRAME           = uframe;
}

/**
 * all sorts of states.
 */

unteger state_val(struct ubject *me) { return me->n; }
char *state_pretty(ubject *me) {
    if (!me->_pretty)
        if (asprintf(&me->_pretty, "~%s (%s)", me->statep->name,
                     me->statep->desc)
            == -1)
            NOPE("urpretty_v: asprintf() fail");
    return me->_pretty;
}


void state_nu(struct ubject *me, void *avoid) {
    ubjstate *argp, *sp;

    argp       = avoid;

    sp         = calloc(1, sizeof(ubjstate));
    sp->name   = argp->name;
    sp->desc   = argp->desc;

    me->statep = sp;
    me->strp   = me->statep->desc;
}

void state_init(void) {
    ubjtype *state;
    ubject *ur;

    state            = calloc(1, sizeof(ubjtype));
    state->name      = "state";
    state->desc      = "truth, falsehood, completion, failure etc.";
    state->fmt       = "~%s~";
    state->children  = calloc(32, sizeof(ubject *));

    ur               = ubjectreg(state);

    ur->len          = sizeof(ubjstate);
    ur->statep       = calloc(1, ur->len);
    ur->statep->name = strdup("urstate");
    ur->statep->desc = strdup("the ur-state");
    ur->nu           = state_nu;
    ur->val          = state_val;
    ur->stroy        = urimmstroy;
    ur->pretty       = state_pretty;

    STATE            = state;

    NUSTATE(udone, "done", "finished");
    NUSTATE(uwin, "win", "success");
    NUSTATE(ufail, "fail", "failure");
    NUSTATE(ustackover, "stackover", "stack overflow");
    NUSTATE(ustackunder, "stackunder", "stack underflow");
    NUSTATE(udivby0, "divby0", "division by zero");
    NUSTATE(uoutof, "outof", "out of data");
    NUSTATE(unotfound, "notfound", "no such thing");
    NUSTATE(uohgodno, "ohgodno", "god's memory is full");
    NUSTATE(ucant, "cant", "can't");
    NUSTATE(uis, "is", "is");
    NUSTATE(uisnt, "isnt", "isn't");
    NUSTATE(ubadfmt, "badfmt", "bad format");
}

/**
 * language primitives.
 */

void utterance_nu(struct ubject *me, void *avoid) {
    me->strp = me->utterancep->desc;
}

void utterance_init(void) {
    ubjtype *utterancet;
    ubject *urutterance;

    utterancet              = calloc(1, sizeof(ubjtype));
    utterancet->name        = "utterance";
    utterancet->desc        = "any command primitive";
    utterancet->fmt         = "'%s";

    urutterance             = ubjectreg(utterancet);
    urutterance->len        = sizeof(utterance);
    urutterance->utterancep = calloc(1, urutterance->len);
    urutterance->nu         = utterance_nu;

    UTTERANCE               = utterancet;
}

/**
 * just symbol table things.
 */

#ifdef U_SIMPLE_SYMTAB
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
    return &uohgodno;
}

ubject *symadd(symtabent *here, char *sym, ubject *up) {
    here       = calloc(1, sizeof(symtabent));
    here->name = strdup(sym);
    here->up   = up;
    return up;
}

ubject *test(ubject *me) {
    ubject *up;

    eprintf("YEAAAAH\n");

    up = ubstantiate(STRING, "kissa");

    return up;
}
#endif

/**
 * light up the tent, put some makeup on the clowns, tell the lion to
 * look angry and roar, make sure the tightrope is taut, put on the
 * top hat etc.
 */
void ubjinit(void) {
    ustate       = USTATE_INIT | USTATE_NO_URURBJECT;

    lessergod    = uhast_init();

    urbjects     = calloc(UBJTYPES, sizeof(ubject *));
    nurbjects    = 0;

    ubjtypes     = calloc(UBJTYPES, sizeof(ubjtype));
    nubjtypes    = 0;

    urtype       = calloc(1, sizeof(ubjtype));

    urtype->name = "urtype";
    urtype->desc =
        "the ur-type, the origin, the one to which others are compared";
    urtype->fmt      = "//~\\%s/~\\\\";

    urtype->children = calloc(1024, sizeof(ubject *));

    ururbject        = ubjectreg(urtype);
    memset(ururbject, 0, sizeof(ubject));

    ustate &= ~USTATE_NO_URURBJECT;

    /**
     * THESE ARE THE DEFAULTS FOR ALL NEW UBJECTS OF ANY UBJTYPE.
     */
    ururbject->_pretty = NULL;
    ururbject->_str    = NULL;

    ururbject->str     = urstr_s;
    ururbject->pretty  = urpretty_s;
    ururbject->len     = 0;
    ururbject->setlen  = ursetlen;
    ururbject->getlen  = urgetlen;
    ururbject->stroy   = urstroy;
    ururbject->copy    = urcopy;
    ururbject->call    = urcall;
    ururbject->nu      = NULL;

    for (int i = 0; i < 26; i++)
        if (urmeths[i])
            ururbject->meths[i] = urmeths[i];

    ururbject->numeths  = uhast_init();
    ururbject->addmeth  = uraddmeth;
    ururbject->callmeth = urcallmeth;

    urtype->children[0] = ururbject;

    state_init();
    integer_init();
    string_init();
    uframe_init();
    utterance_init();

    ustate &= ~USTATE_INIT;
}
