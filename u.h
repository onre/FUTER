#pragma once

#include "ubject.h"

#define U                "['ju:]"

#define U_MAX_PROMPT_LEN 16
#define U_DELIM          " \t\n"

#define U_METH_DELIM     "."
#define U_IMM_STR_DELIM  '"'

#define U_HISTORY_FILE   ".u_history"

#define UARGS            8
#define UFRAMES          256
#define STAKMAX          1024
#define STRMAX           1048576

typedef struct u_repl_state {
    char *history_file;
    enum verbosity {
	U_V_TERSE,
	U_V_VERBOSE
    } verbose;
    enum mode {
	U_M_REPL,
	U_M_FILE,
    } mode;
    enum interp {
	U_I_EXECUTE,
	U_I_GATHER,
    } interp;
} u_repl_state;

int u_init(int argc, char **argv);
void u_process_file(char *path, ...);
char *u_read_line(void);
void u_process_line(void);
void u_repl(void);

extern uhast *god;

extern ubject **stakp, **stak;

ubject *u_quit(void);
ubject *u_help(void);
ubject *u_identify(void);
ubject *u_printstak(void);
ubject *u_back(void);
ubject *u_beginlist(void);
ubject *u_endlist(void);
ubject *u_hexfmt(void);
ubject *u_decfmt(void);
ubject *u_binfmt(void);

extern u_repl_state u_state;

ubject *u_stats(void);
ubject *u_verbose(void);

void stakrip(void);
ubject *stakpop(void);
ubject *stakpush(ubject *u);

void ubj_uarg(ubject *up, uint8_t ui);
void ubj_deuarg(ubject *up, uint8_t ui);

int nstak(void);
void uidentify(ubject *u);

void nuframe(uframe **);
void olframe(uframe *);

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
    "  immediate integers are turned into ubjects. immediate strings should begin\n"     \
    "  and end with a quotation mark " U_ATTR_I                                          \
    "\"like this\"" U_ATTR_NO_I ". states can be referred to as \n"                      \
    "  " U_ATTR_I "~state" U_ATTR_NO_I ", utterances as " U_ATTR_I                       \
    "'utterance" U_ATTR_NO_I ".\n\n"

extern unsigned int ustate;

extern ubject **uarg;
