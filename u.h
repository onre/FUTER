#pragma "once"

#include "flucky-luke.h"
#include "ubject.h"

#define U                "['ju:]"

#define U_MAX_PROMPT_LEN 16
#define U_DELIM          " \t\n"

#define U_METH_DELIM     "."
#define U_IMM_STR_DELIM  '\''

#define U_HISTORY_FILE   ".u_history"

#define UARGS            8
#define UFRAMES          256
#define STAKMAX          1024
#define STRMAX           1048576

typedef struct u_repl_state {
    char *history_file;
    int verbose;
} u_repl_state;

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

ubject *u_hexfmt(void);
ubject *u_decfmt(void);
ubject *u_stats(void);
ubject *u_verbose(void);

static ubject *stakpop(void);
static ubject *stakpush(ubject *u);
static int nstak(void);
static void uidentify(ubject *u);

static void nuframe(uframe **);
static void olframe(uframe *);

#define U_ATTR_B      "\033[1m"
#define U_ATTR_NO_B   "\033[22m"
#define U_ATTR_I      "\033[3m"
#define U_ATTR_NO_I   "\033[23m"
#define U_ATTR_U      "\033[4m"
#define U_ATTR_NO_U   "\033[24m"
#define U_ATTR_BL     "\033[5m"
#define U_ATTR_NO_BL  "\033[25m"
#define U_ATTR_INV    "\033[7m"
#define U_ATTR_NO_INV "\033[27m"
#define U_ATTR_NO     "\033[0m"
#define U_ATTR_WHITE  "\033[1;97m"

#define U_HELP_INTRO                                                                     \
    "  the first (and only) law: everything is a primitive.\n\n"                         \
    "  there is an infinitely deep chasm known as \"the stack\". there is also a god.\n" \
    "  only the primitives god knows by name can survive outside the stack.\n\n"         \
    "  immediate integers can be entered as is, immediate strings should begin with\n"   \
    "  an apostrophe character (').\n\n"

extern unsigned int ustate;
