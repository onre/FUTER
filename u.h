#pragma "once"

#include "flucky-luke.h"
#include "ubject.h"

#define U_MAX_PROMPT_LEN 16
#define U_DELIM          " \t\n"

#define U_METH_DELIM     "."
#define U_IMM_STR_DELIM  '\''

#define UARGS            8
#define UFRAMES          256
#define STAKMAX          1024
#define STRMAX           1048576

void u_init(void);
void u_repl(void);

ubject *u_quit(void);
ubject *u_help(void);
ubject *u_identify(void);
ubject *u_printstak(void);
ubject *u_plus(void);
ubject *u_minus(void);
ubject *u_multiply(void);
ubject *u_divide(void);
ubject *u_modulo(void);
ubject *u_pop(void);
ubject *u_back(void);
ubject *u_pray(void);
ubject *u_apostatize(void);
ubject *u_baptize(void);
ubject *u_enter(void);
ubject *u_uframe(void);
ubject *u_beginlist(void);
ubject *u_endlist(void);
ubject *u_swap(void);
ubject *u_duplicate(void);
ubject *u_lt(void);
ubject *u_gt(void);
ubject *u_eq(void);
ubject *u_fmt(void);

static ubject *stakpop(void);
static ubject *stakpush(ubject *u);
static int nstak(void);
static void uidentify(ubject *u);

static size_t nuframe(uframe **);
static void olframe(uframe *);
