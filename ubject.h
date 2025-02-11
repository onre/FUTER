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

/**
 * ubject defaults:
 *
 * assign		urassign
 * str			urstr
 * len			0
 * avoid		NULL
 * setlen		ursetlen
 * getlen		urgetlen
 * stroy		urstroy
 * copy			urcopy
 *
 */
typedef struct ubject *(*numethp)(struct ubject *me);

typedef struct ubject {
    struct ubjtype *type;
    union {
        unteger integer;
        char *strp;
        struct uframe *ufp;
        void *avoid;
    };
    struct ubject *(*meths[26])(struct ubject *me);
    uhast *numeths;
    unteger len;
    int (*assign)(struct ubject *me, void *val);
    char *(*str)(struct ubject *me);
    char *_str;
    char *(*pretty)(struct ubject *me);
    char *_pretty;
    unteger (*val)(struct ubject *me);
    /**
     * setlen() must be called before assign
     */
    unteger (*getlen)(struct ubject *me);
    void (*setlen)(struct ubject *me, unteger len);
    void (*stroy)(struct ubject *me);
    struct ubject *(*copy)(struct ubject *me);
    struct ubject *(*call)(struct ubject *me, char name);
    unteger n;
    unteger refs;
    struct ubject *(*addmeth)(struct ubject *me, char *name,
                              numethp meth);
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
    ubjectm **meths;
    ubject *urbject;
    unteger n;
} ubjtype;

/**
 * raise the tent, put makeup on clowns, tell the lion to look angry
 * and roar ...
 */
void ubjinit(void);
void ubjstats(void);

/**
 * register an ubject type, add it to urbjects and return a pointer to
 * the ur-bject.
 */
ubject *ubjectreg(ubjtype *);

/**
 * return an ubject of the type. optionally assign a value.
 */
ubject *ubstantiate(ubjtype *, void *, unteger);

ubjtype *nubjtype(void);
ubject *nubject(void);

extern ubjtype *STRING;
extern ubjtype *INTEGER;
extern ubjtype *STATE;
extern ubjtype *UFRAME;
extern ubjtype *UTTERANCE;

#define NUSTATE(__sym, __wut)                                          \
    do {                                                               \
        __sym = *ubstantiate(STATE, __wut, strlen(__wut) + 1);         \
    } while (0)

#define USTATES                                                        \
    udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof,      \
        unotfound, usymtabfull, ucant, uis, uisnt, ufmt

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

extern ubjtype **ubjtypes;
extern int nubjtypes;
