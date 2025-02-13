#pragma once

#include "flucky-luke.h"
#include "utype.h"
#include "uhast.h"

#define SYMS                 1024

#define UBJTYPES             1024

#define UBJECT_IMMUTABLE     1

#define USTATE_INIT          1
#define USTATE_UBSTANTIATING (1 << 1)
#define USTATE_UBJTYPING     (1 << 2)
#define USTATE_NO_URURBJECT  (1 << 3)
#define USTATE_LITERAL       (1 << 4)

typedef struct ubject *(*numethp)(struct ubject *me);

/* ubjtype specific data structures */

typedef struct ubjstate {
    char *name;
    char *desc;
} ubjstate;

typedef struct ubjio {
    char *path;
    int fd;
    char *buf;
} ubjio;

typedef struct ubjserio {
    char *path;
    int fd;
    char *buf;
    int speed;
} ubjserio;

typedef struct ubjwin {
    uint16_t width;
    uint16_t height;
} ubjwin;

typedef struct ubjpoint {
    uint16_t x;
    uint16_t y;
} ubjpoint;

typedef struct ubjstring {
    char *bytes;
    size_t len;
} ubjstring;

typedef struct ubject {
    struct ubjtype *type;

    unteger n;    /* n'th instance of this ubjtype */
    unteger refs; /* refcount */
    char *strp;   /* quick access to string interpretation */

    size_t len;   /* instance data length */
    union {       /* instance data */
        unteger integer;
        ubjstring *stringp;
        struct uframe *uframep;
        struct utterance *utterancep;
        ubjstate *statep;
        ubjio *iop;
        ubjserio *seriop;
        ubjwin *winp;
        ubjpoint *pointp;
        void *avoid;
    };
    struct ubject *(*meths[26])(struct ubject *me); /* old meths */
    uhast *numeths; /* nu meth hash table */

    void (*nu)(struct ubject *me, void *avoid);

    char *(*str)(
        struct ubject *me); /* string representation for coercion */
    char *_str;             /* cache */
    char *(*pretty)(
        struct ubject *me); /* string representation for printing */
    char *_pretty;          /* another cache */
    unteger (*val)(struct ubject *me);
    unteger (*getlen)(struct ubject *me);
    void (*setlen)(struct ubject *me,
                   unteger len); /* call before assigning */
    void (*stroy)(struct ubject *me);
    struct ubject *(*copy)(struct ubject *me);
    struct ubject *(*call)(struct ubject *me,
                           char name); /* old meths */
    /* add a nu-meth */
    struct ubject *(*addmeth)(struct ubject *me, char *name,
                              numethp meth);
    /* call a nu-meth */
    struct ubject *(*callmeth)(struct ubject *me, char *name);
} ubject;

typedef struct utterance {
    char *verb;
    char *desc;
    int nargs;
    ubject *(*doit)(void);
} utterance;

typedef struct uframe {
    ubject **uarg;
    utterance *curcmd;
    ubject **stak, **stakp;
    unteger n;
} uframe;

typedef struct uknown {
    ubject *ubj;
    char *name;
    int refcnt;
} uknown;

typedef struct ubjectm {
    char *name;
    char *desc;

    ubject *(*doit)(ubject *);
} ubjectm;

typedef struct ubjtype {
    char *name;
    char *desc;
    char *fmt;
    char *_hexfmt;
    char *_decfmt;
    ubjectm **meths;
    ubject *urbject;
    unteger n;
    ubject **children;
} ubjtype;

void ubjinit(void);
void ubjstats(void);

ubject *ubjectreg(ubjtype *);

ubject *ubstantiate(ubjtype *, void *);

ubjtype *nubjtype(void);
ubject *nubject(void);

extern ubjtype *STRING;
extern ubjtype *INTEGER;
extern ubjtype *STATE;
extern ubjtype *UFRAME;
extern ubjtype *UTTERANCE;

#define NUSTATE(__sym, __name, __desc)                                 \
    do {                                                               \
        ubjstate statep;                                               \
        ubject *up;                                                    \
        statep.name = __name;                                          \
        statep.desc = __desc;                                          \
        __sym       = *ubstantiate(STATE, &statep);                    \
        uhast_set(lessergod, __name, &__sym, sizeof(ubject *));        \
    } while (0)

#define USTATES                                                        \
    udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof,      \
        unotfound, uohgodno, ucant, uis, uisnt, ubadfmt

extern ubject USTATES;

/**
 * .i   integer value
 * .s   string representation
 * .u   urbject so ubject.u.s gives us the type
 *
 * io obj
 *
 * .r       1 read n
 * .w       1 write 
 * .rtil    1 read until
 * .timeo   1 set rd/wr timeout
 *
 * fio obj
 *
 * .path    1 path
 * .setpath 1 path
 *
 * serio obj
 *
 * .baud      get baud
 * .setbaud 1 set baud
 *
 * utterance obj
 *
 * .doit
 * .nargs
 * .verb
 *
 * LISTS?!? ( starts, ) ends
 *
 * list evaluated run-time
 * ( 33 44 + ) 
 * #arith
 * ...ends up with unevaluated list of ubjects & utterance stored in word "arith"
 * $arith go
 * ...evaluate arith in place, destroying it
 * @arith go
 * ...make a copy of arith
 * "arith"
 * ...push string 'arith' on stack
 * ...reserved words trigger what? -> everything is an ubject
 *
 * 
 */

ubject *methi(ubject *me);
ubject *meths(ubject *me);

/**
 * TODO: use this.
 */
typedef struct usymtab {
    struct symtabent **ents;   /* just keep on adding to end */
    struct symtabent **alphab; /* lowercase alphabetically sorted */
    struct symtabent *lastent; /* for quick addition */
    unteger nents;             /* how many do we have? */
} usymtab;

typedef struct symtabent {
    char *name;
    ubject *up;
} symtabent;

ubject *symget(char *sym);
ubject *symset(char *sym, ubject *up);
ubject *symadd(symtabent *here, char *sym, ubject *up);

/**
 * ...instead of that one, we got ourselves a hash table implementation!
 */

extern ubjtype **ubjtypes;
extern int nubjtypes;

extern uhast *lessergod;
