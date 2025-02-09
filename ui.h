#pragma "once"

#include "ubject.h"

#define UI_MAX_PROMPT_LEN 16
#define UI_DELIM          " \t"

#define UARGS             8

#define UFRAMES           256

#define UITEM_STATE       0
#define UITEM_INT         1
#define UITEM_STR         2
#define UITEM_OBJ         3

#define U_STATE           &(uitemts[UITEM_STATE])
#define U_INT             &(uitemts[UITEM_INT])
#define U_STR             &(uitemts[UITEM_STR])
#define U_OBJ             &(uitemts[UITEM_STR])

#define UITEM_ISSTATE(_u) (_u->type == &uitemts[UITEM_STATE])
#define UITEM_ISINT(_u)   (_u->type == &uitemts[UITEM_INT])
#define UITEM_ISSTR(_u)   (_u->type == &uitemts[UITEM_STR])
#define UITEM_ISOBJ(_u)   (_u->type == &uitemts[UITEM_OBJ])

#define UISSTATE(_u)      (_u->type == &uitemts[UITEM_STATE])
#define UISINT(_u)        (_u->type == &uitemts[UITEM_INT])
#define UISSTR(_u)        (_u->type == &uitemts[UITEM_STR])
#define UISOBJ(_u)        (_u->type == &uitemts[UITEM_OBJ])

#define STAKMAX           1024

#if 0
typedef struct uitemt {
    char *name;
    char *(*tostr)(void *);
    long (*toint)(void *);
    void (*toobj)(void *);
} uitemt;

typedef struct uitem {
    uitemt *type;
    char *name;
    union {
        long val;
        char *strp;
        void *objp;
    };
} uitem;
#endif

void ui_init(void);
void ui_loop(void);

typedef struct utterance {
    char *verb;
    char *desc;
    int nargs;
    ubject *(*doit)(void);
} utterance;

ubject *ui_quit(void);
ubject *ui_help(void);
ubject *ui_identify(void);
ubject *ui_printstak(void);
ubject *ui_plus(void);
ubject *ui_minus(void);
ubject *ui_multiply(void);
ubject *ui_divide(void);
ubject *ui_modulo(void);
ubject *ui_pop(void);
ubject *ui_back(void);
ubject *ui_pray(void);

static ubject *stakpop(void);
static ubject *stakpush(ubject *u);
static int nstak(void);
static void uidentify(ubject *u);

typedef struct uframe {
    ubject **uarg;
    utterance *curcmd;
    ubject **stak, **stakp;
} uframe;

static void nuframe(uframe **);
static void olframe(uframe *);
