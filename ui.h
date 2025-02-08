#pragma "once"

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

void ui_init(void);
void ui_loop(void);

typedef struct utterance {
    char *verb;
    char *desc;
    int nargs;
    uitem *(*handler)(void);
} utterance;

uitem *ui_quit(void);
uitem *ui_help(void);
uitem *ui_identify(void);
uitem *ui_printstak(void);
uitem *ui_plus(void);
uitem *ui_minus(void);
uitem *ui_multiply(void);
uitem *ui_divide(void);
uitem *ui_modulo(void);
uitem *ui_pop(void);
uitem *ui_integer(void);
uitem *ui_chop(void);
uitem *ui_back(void);

static void stroy(uitem *u);
static uitem *stakpop(void);
static uitem *stakpush(uitem *u);
static int nstak(void);
static void uidentify(uitem *u);
static uitem *uinit(uitemt *, void *, char *);
static uitem *uinitfree(uitemt *, void *, char *);

static uitem *ucopy(uitem *);

typedef struct uframe {
    uitem **uarg;
    uicmd *curcmd;
    uitem **stak, **stakp;
} uframe;

static void nuframe(uframe **);
static void olframe(uframe *);

typedef struct ustat {
    unsigned int uinits;
    unsigned int stroys;
    unsigned int nuframes;
} ustat;
