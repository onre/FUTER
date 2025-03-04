/**
 * u.c: the u (['ju:]) language.
 */

#include "u.h"
#include "u_os.h"
#include "ubject.h"
#include "ustat.h"
#include "uvers.h"
#include "u_macros.h"

#include "utterance/arithmetic.h"
#include "utterance/bitwise.h"
#include "utterance/clr.h"
#include "utterance/comparison.h"
#include "utterance/duplicate.h"
#include "utterance/enter.h"
#include "utterance/fmt.h"
#include "utterance/pop.h"
#include "utterance/religion.h"
#include "utterance/swap.h"
#include "utterance/uframe.h"
#include "utterance/xecution.h"

ubject *u_xx(void);

uhast *god;
unsigned int ustate;

utterance utils[] = {
    {.verb = ",q", .desc = "choose life", .nargs = 0, .doit = u_quit},
    {.verb  = ",h",
     .desc  = "show this help",
     .nargs = 0,
     .doit  = u_help},
    {.verb  = ",s",
     .desc  = "print the stack contents",
     .nargs = 0,
     .doit  = u_printstak},
    {.verb  = ",x",
     .desc  = "print integers in hexadecimal",
     .nargs = 0,
     .doit  = u_hexfmt},
    {.verb  = ",d",
     .desc  = "print integers in decimal",
     .nargs = 0,
     .doit  = u_decfmt},
    {.verb  = ",b",
     .desc  = "print integers in binary",
     .nargs = 0,
     .doit  = u_binfmt},
    {.verb = ",i",
     .desc =
         "print information about the state of " U_ATTR_I U U_ATTR_NO_I,
     .nargs = 0,
     .doit  = u_stats},
    {.verb  = ",v",
     .desc  = "change the amount of verbosity",
     .nargs = 0,
     .doit  = u_verbose},
    {0},
};

utterance utterances[] = {
    {.verb = "+", .desc = "add", .nargs = 2, .doit = u_plus},
    {.verb = "-", .desc = "subtract", .nargs = 2, .doit = u_minus},
    {.verb = "*", .desc = "multiply", .nargs = 2, .doit = u_multiply},
    {.verb = "/", .desc = "divide", .nargs = 2, .doit = u_divide},
    {.verb = "%", .desc = "modulo", .nargs = 2, .doit = u_modulo},
    {.verb = ".", .desc = "pop", .nargs = 1, .doit = u_pop},
    {.verb  = "(",
     .desc  = "start a list",
     .nargs = 1,
     .doit  = u_beginlist},
    {.verb = ")", .desc = "end a list", .nargs = 1, .doit = u_endlist},
    {.verb = "<", .desc = "less than", .nargs = 2, .doit = u_lt},
    {.verb = ">", .desc = "greater than", .nargs = 2, .doit = u_gt},
    {.verb = "=", .desc = "equals", .nargs = 2, .doit = u_eq},
    {.verb = "<<", .desc = "shift left", .nargs = 2, .doit = u_lshift},
    {.verb = ">>", .desc = "shift right", .nargs = 2, .doit = u_rshift},
    {.verb = "&", .desc = "and", .nargs = 2, .doit = u_and},
    {.verb = "|", .desc = "or", .nargs = 2, .doit = u_or},
    {.verb = "~", .desc = "negate", .nargs = 1, .doit = u_neg},
    {.verb  = "..",
     .desc  = "swap topmost items",
     .nargs = 2,
     .doit  = u_swap},
    {.verb  = "dup",
     .desc  = "duplicate",
     .nargs = 1,
     .doit  = u_duplicate},
    {.verb  = "clr",
     .desc  = "clear the stack",
     .nargs = 0,
     .doit  = u_clear},
    {.verb  = "@",
     .desc  = "ask for a u-frame, representing the present",
     .nargs = 0,
     .doit  = u_uframe},
    {.verb  = "e",
     .desc  = "enter the u-frame, without fear",
     .nargs = 1,
     .doit  = u_enter},
    {.verb  = "def",
     .desc  = "baptize the primitive, so it can be called by name",
     .nargs = 2,
     .doit  = u_baptize},
    {.verb = "--",
     .desc =
         "apostatize thus named primitive, stripping it of its name",
     .nargs = 1,
     .doit  = u_apostatize},
    {.verb  = "!",
     .desc  = "call for the named primitive to appear",
     .nargs = 1,
     .doit  = u_pray},
    {.verb  = "fmt",
     .desc  = "format a string, replacing # with representations",
     .nargs = 1,
     .doit  = u_fmt},
    {.verb  = "back",
     .desc  = "ride the silver machine for n steps",
     .nargs = 1,
     .doit  = u_back},
    {.verb = ",xx",
     .desc = "salsa especial del dia con un poquitito de " U_ATTR_I
             "\"testing\"" U_ATTR_NO_I,
     .nargs = 1,
     .doit  = u_xx},
    {0},
};


char *prompt, *promptfmt;

static char *line = (char *) NULL;

static utterance *curcmd;

ubject **stak, **stakp;

ubject **uarg;

ustat ustats;

u_repl_state u_state;

static uframe **uframes;
static int nuframes;

static int ndecimals(long n) {
    int ret = 1;
    while ((n = n / 10))
        ret++;
    return ret;
}

void stakrip(void) {
    ubject *rip;

    if (!nstak())
        return;

    rip = *--stakp;
    rip->refs--;
    if (!rip->refs)
        rip->stroy(rip);
}

ubject *stakpop(void) {
    ubject *up;

    if (!nstak())
        return &ustackunder;

    up = *--stakp;
    up->refs--;
    return up;
}

ubject *stakpush(ubject *up) {
    if (!up)
        return NULL;

    if (nstak() > STAKMAX)
        return &ustackover;

    up->refs++;

    *stakp++ = up;
    return up;
}

inline int nstak(void) { return stakp - stak; }

void uidentify(ubject *up) {
    eprintf("%-40s" U_ATTR_I "%-14s" U_ATTR_NO_I, up->pretty(up),
            up->type->name);
}

int u_init(int argc, char **argv) {
    utterance *uttp;
    char *homeptr;
    int ret;

    ret = 0;

    ubjinit();

    homeptr         = getenv("HOME");

    u_state.verbose = U_V_VERBOSE;
    u_state.mode    = U_M_REPL;

    if (homeptr) {
        asprintf(&u_state.history_file, "%s/" U_HISTORY_FILE, homeptr);
        using_history();
        read_history(u_state.history_file);
    } else {
        u_state.history_file = NULL;
        eprintf("$HOME not set, history won't be saved\n");
    }

    god  = uhast_init();

    uttp = utterances;

    while (uttp->verb) {
        ubject *up;
        up = ubstantiate(UTTERANCE, uttp);
        uhast_set(god, uttp->verb, up, sizeof(ubject));
        uttp++;
    }

    memset(&ustats, 0, sizeof ustats);

    uframes   = calloc(UFRAMES, sizeof(uframe *));

    uarg      = calloc(UARGS, sizeof(ubject *));
    stak      = calloc(STAKMAX, sizeof(ubject *));
    stakp     = stak;

    prompt    = calloc(1, U_MAX_PROMPT_LEN);
    promptfmt = calloc(1, U_MAX_PROMPT_LEN);

    strcpy(promptfmt, "%d:> ");

    if (argc > 1)
        for (int i = 1; i < argc; i++) {
            u_process_file(argv[i]);
            ret++;
        }
    return ret;
}

void u_process_file(char *path, ...) {
    FILE *fp;
    size_t len;

    fp = fopen(path, "r");

    if (fp == NULL) {
        perror(path);
        exit(-1);
    }

    if (line) {
        free(line);
        line = NULL;
    }

    u_state.mode = U_M_FILE;

    while (getline(&line, &len, fp) != -1)
        u_process_line();

    while (nstak()) {
        ubject *up;

        up = stakpop();

        printf("%s\n", up->str(up));
    }
}

char *u_read_line(void) {
    if (line) {
        free(line);
        line = (char *) NULL;
    }

    sprintf(prompt, promptfmt, nstak());

    line = readline(prompt);

    if (line && *line)
        add_history(line);

    return line;
}

void nuframe(uframe **uf) {
    static unteger nth;

    ustats.nuframes++;

    (*uf)        = calloc(1, sizeof(uframe));

    /* TODO: revisit */
    (*uf)->uarg  = calloc(UARGS, sizeof(ubject *));
    (*uf)->stak  = calloc(STAKMAX, sizeof(ubject *));

    (*uf)->stakp = (*uf)->stak + (stakp - stak);

    for (int i = 0; i < (stakp - stak); i++)
        if (stak[i])
            (*uf)->stak[i] = stak[i]->copy(stak[i]);
        else {
            (*uf)->stak[i] = calloc(1, sizeof(ubject));
        }

    (*uf)->curcmd = curcmd;
    (*uf)->n      = nth++;
}

void olframe(uframe *uf) {
    uarg   = uf->uarg;
    stak   = uf->stak;
    stakp  = uf->stakp;
    curcmd = uf->curcmd;
}

void ubj_uarg(ubject *up, uint8_t ui) {
    if (!up)
        NOPE("up == NULL");
    if (ui >= UARGS)
        NOPE("ui >= UARGS");
    if (uarg[ui])
        NOPE("there is someone in there");

    uarg[ui] = up;

    up->refs++;
}

void ubj_deuarg(ubject *up, uint8_t ui) {
    if (!up)
        NOPE("up == NULL");
    if (ui >= UARGS)
        NOPE("ui >= UARGS");
    if (!uarg[ui])
        NOPE("...but there is only darkness?");
    if (uarg[ui] != up)
        NOPE("...but that's not you?");

    uarg[ui] = NULL;

    up->refs--;
    if (!up->refs)
        up->stroy(up);
}

char *u_find_next_str_delim(char *linep, int n) {
    char *linepp;

    linepp = linep;

    while (*linepp != 0 && linepp - linep < n)
        if (*linepp == U_IMM_STR_DELIM)
            return linep;

    return NULL;
}

int line_count_quotes(void) {
    char *linep;
    int count;

    count = 0;
    linep = line;

    while (*linep != 0) {
        if (*linep == U_IMM_STR_DELIM)
            count++;
        linep++;
    }
    return count;
}

void u_process_line(void) {
    ubject *up;
    utterance *uttp;
    char *vsaveptr, *msaveptr, *verb, *meth;
    int any;

    any = 0;

    if (!line)
        u_quit();

#if 0
    int quotes;
    
    quotes = line_count_quotes();

    if (quotes) {
        if (quotes % 2) {
            eprintf("multi-line strings not supported (yet)\n");
            return;
        }

	
    }
#endif

    verb = strtok_r(line, U_DELIM, &vsaveptr);

    up   = NULL;

    if (!verb)
        return;

    /**
     * look for a meth invocation before doing anything else
     *
     * 1. find a reserved word
     * 2. failing that, check the symbol table
     * 3. failing even that, ubstantiate
     *
     * ...then, if we have an ubject, do the meth ritual (if found)
     *
     * TODO: nu meths
     *
     */

    do {
        meth   = strtok_r(verb, U_METH_DELIM, &msaveptr);
        curcmd = 0;

        uttp   = utils;

        while (uttp->verb) {
            if (!strcmp(verb, uttp->verb)) {
                curcmd = uttp;
                break;
            }
            uttp++;
        }

        if (curcmd) {
            if (curcmd->doit == u_quit)
                free_history_entry(remove_history(history_length - 1));
            curcmd->doit();
            any = 1;
            continue;
        }

        uttp = utterances;

        while (uttp->verb) {
            if (!strcmp(verb, uttp->verb)) {
                curcmd = uttp;
                break;
            }
            uttp++;
        }

        nuframe(&uframes[nuframes]);
        nuframes++;

        if (nuframes == UFRAMES)
            nuframes = 0;

        if (!curcmd) {
            unteger l;
            char *strp;
            char *endp = 0;

            strp       = strdup(verb);

            l          = strtol(strp, &endp, 0);

            if (!*endp) {
                up = ubstantiate(INTEGER, &l);
            } else if (verb[0] == '~') {
                for (int i = 1; i < STATE->n; i++) {
                    if (!strcmp((verb + 1),
                                STATE->children[i]->statep->name)) {
                        up = STATE->children[i];
                        break;
                    }
                }
                if (!up) {
                    eprintf("%s?\n", verb);
                    continue;
                }
            } else if (verb[0] == U_IMM_STR_DELIM) {
                ubjstring str;

                str.len =
                    strlen(verb); /* the \0 is compensated cleverly */
                str.bytes = ++verb;
                up        = ubstantiate(STRING, &str);
                verb--;
            } else if (uhast_got(god, verb) == UHAST_OK) {
                uhastent *entp;
                entp = uhast_get(god, verb);
                up   = entp->data;
            }

            if (!up) {
                eprintf("%s?\n", verb);
                continue;
            }

            any = 1;
            stakpush(up);
            free(strp);
        } else {
            memset(uarg, 0, UARGS * sizeof(ubject *));

            if (nstak() < curcmd->nargs) {
                up = stakpush(&ustackunder);

            } else {
                for (int i = 0; i < curcmd->nargs; i++)
                    ubj_uarg(*(stakp - (1 + i)), i);
                /* uarg[i] = *(stakp - (1 + i)); */

                up = stakpush(curcmd->doit());
            }
            any = 1;
        }

        while ((meth = strtok_r(NULL, U_METH_DELIM, &msaveptr))) {
            stakpush(up->call(up, meth[0]));
        }
    } while ((verb = strtok_r(NULL, U_DELIM, &vsaveptr)));

    if (!any)
        free_history_entry(remove_history(history_length - 1));

    if (u_state.mode == U_M_REPL && stakp != stak && up) {
        eprintf("     ");
        uidentify(*(stakp - 1));
        eprintf("\n");
    }
}

void sigh(int signum) {
    switch (signum) {
    case SIGINT:
        eprintf(
            "\n*KABOOM*! it's an interrupt! everything collapses...\n");
        break;
    default:
        eprintf("what is this signal?\n");
    }
    u_quit();
    __builtin_unreachable();
}

void u_repl(void) {
    struct sigaction sa;

    memset(&sa, 0, sizeof(struct sigaction));

    sa.sa_handler = &sigh;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
        exit(-1);
    }

    eprintf("\n  " U_ATTR_I U U_ATTR_NO_I
            " v.%ld\n\ntype ,h for help, ,q to quit.\n",
            U_VERS);
    while (1) {
        u_read_line();
        u_process_line();
    }
}

ubject *u_stats(void) {
    ubjstats();
    eprintf("\n " U_ATTR_I "ubstantiations, stroys, uframes" U_ATTR_NO_I
            "\n\n");
    eprintf(" %8d ubstantiations %8d stroys\n", ustats.ubstantiations,
            ustats.stroys);
    eprintf(" %8d nuframes       %8d olframes\n\n", ustats.nuframes,
            ustats.olframes);
    return NULL;
}

ubject *u_quit(void) {
    if (u_state.history_file)
        write_history(u_state.history_file);

    eprintf("\nsee you " U_ATTR_I "([si: 'ju:])" U_ATTR_NO_I "!\n\n");
    exit(0);
}

void _print_utterances(utterance *uttp) {
    while (uttp->verb) {
        eprintf(U_ATTR_I " %9s" U_ATTR_NO, uttp->verb);

        if (uttp->nargs)
            eprintf(" " U_ATTR_I "(%1d)" U_ATTR_NO " %s\n", uttp->nargs,
                    uttp->desc);
        else
            eprintf("     %s\n", uttp->desc);

        uttp++;
    }
}

ubject *u_help(void) {
    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U "the canon" U_ATTR_NO
            "\n\n");

    eprintf(U_HELP_INTRO);

    eprintf(" " U_ATTR_WHITE U_ATTR_I U_ATTR_U
            "internal utterances" U_ATTR_NO "\n\n");

    /*"(will not change the state of the microcosm):\n\n"); */

    _print_utterances(utils);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U U
            "-language utterances" U_ATTR_NO "\n\n");

    _print_utterances(utterances);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U
            "known ubjects" U_ATTR_NO "\n\n");

    for (int i = 0; i < nubjtypes; i++)
        eprintf(U_ATTR_I "%12s" U_ATTR_NO "   %s\n", ubjtypes[i]->name,
                ubjtypes[i]->desc);

    eprintf("\n");
    return NULL;
}

ubject *u_printstak(void) {
    ubject **up;
    char *topfmt, *fmt;

    if (!nstak()) {
        eprintf("stak is devoid of primitives.\n");
        return NULL;
    }

    up = stakp - 1;

    asprintf(&topfmt, U_ATTR_WHITE "[%%%dld]: ", ndecimals(nstak()));
    asprintf(&fmt, " %%%dld : ", ndecimals(nstak()));

    while (up >= stak) {
        if (up == stakp - 1)
            eprintf(topfmt, up - stak);
        else
            eprintf(fmt, up - stak);
        uidentify(*up);
        if (up == stakp - 1)
            eprintf(U_ATTR_NO);
        eprintf("\n");
        up--;
    }

    free(topfmt);
    free(fmt);

    return NULL;
}

ubject *u_integer(void) {
    ubject *up;
    long l;

    l  = uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    ubj_deuarg(uarg[0], 0);
    stakrip();

    return up;
}

ubject *u_back(void) {
    int n;

    n = uarg[0]->val(uarg[0]);

    olframe(uframes[n]);

    return NULL;
}

ubject *u_beginlist(void) { return NULL; }
ubject *u_endlist(void) { return NULL; }

ubject *u_xx(void) {
#if 0
    char **keys, **keyp;

    keys = uhast_keys(god);

    keyp = keys;
    
    if (!keys) {
        eprintf("god knows nothing\n");
	return NULL;
    }

    while (*keys) {
	eprintf("%s ", *keys);
	keys++;
    }
    eprintf("\n");

    free(keyp);

    return NULL;
#endif
    if (uarg[0]->type == UTTERANCE) {
        ubject *up;

        if (nstak() < uarg[0]->utterancep->nargs) {
            return &ustackunder;
        }

        up = uarg[0];
        for (int i = 0; i < up->utterancep->nargs; i++)
            uarg[i] = *(stakp - (i + 2));
        return up->utterancep->doit();
    } else
        return &ucant;
}

ubject *u_binfmt(void) {
    INTEGER->fmt = INTEGER->_binfmt;

    if (u_state.verbose > U_V_TERSE)
        eprintf("exotic.\n");

    return NULL;
}

ubject *u_hexfmt(void) {
    INTEGER->fmt = INTEGER->_hexfmt;

    if (u_state.verbose > U_V_TERSE)
        eprintf("hex, you say? fine!\n");

    return NULL;
}

ubject *u_decfmt(void) {
    INTEGER->fmt = INTEGER->_decfmt;

    if (u_state.verbose > U_V_TERSE)
        eprintf("decimals it'll be, then.\n");

    return NULL;
}

ubject *u_verbose(void) {
    u_state.verbose = u_state.verbose ? U_V_TERSE : U_V_VERBOSE;

    if (u_state.verbose > U_V_TERSE)
        eprintf("reporting verbosely.\n");
    else
        eprintf("not reporting verbosely.\n");

    return NULL;
}
