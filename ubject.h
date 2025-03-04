#pragma once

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
 *  ( turns off execution, ) turns it back on
 *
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

#ifdef U_SIMPLE_SYMTAB
ubject *symget(char *sym);
ubject *symset(char *sym, ubject *up);
ubject *symadd(symtabent *here, char *sym, ubject *up);
#endif
