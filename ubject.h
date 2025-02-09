#pragma once

#include <string.h>

typedef long unteger;

typedef struct ubject {
    struct ubjectt *type;
    struct ubjectm **meths;
    void *avoid; /* instance storage */
    unteger len;
    int (*assign)(struct ubject *me, void *val);
    char *(*str)(struct ubject *me);
    unteger (*val)(struct ubject *me);
    /**
     * setlen() must be called before assign
     */
    unteger (*getlen)(struct ubject *me);
    void (*setlen)(struct ubject *me, long len);
    void (*stroy)(struct ubject *me);
    struct ubject *(*copy)(struct ubject *me);
} ubject;

typedef struct uknown {
    ubject *ubj;
    char *name;
    int refcnt;
} uknown;

typedef struct ubjectm {
    char *name;
    char *desc;
    ubject *(*handler)(ubject *);
} ubjectm;

typedef struct ubjectt {
    char *name;
    char *desc;
    char *fmt;
    ubjectm **meths;
    ubject *urbject;
} ubjectt;

/**
 * raise the tent, put makeup on clowns, tell the lion to look angry
 * and roar ...
 */
void ubjinit(void);

/**
 * register an ubject type, add it to urbjects and return a pointer to
 * the ur-bject.
 */
ubject *ubjectreg(ubjectt *);

/**
 * return an ubject of the type.
 */
ubject *ubstantiate(ubjectt *);

extern ubjectt *STRING;
extern ubjectt *INTEGER;

extern ubject udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof;

/**
 * .i   integer value
 * .s   string representation
 * .ur  urbject so ubject.ur.name gives us the type
 */

typedef struct string_avoid {
    size_t len;
    char *str;
} string_avoid;

/**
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
