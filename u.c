/**
 * u.c: the u (['ju:]) language.
 */

#include "flucky-luke.h"

#include "u.h"
#include "hpgl.h"
#include "mem.h"
#include "serial.h"
#include "ubject.h"
#include "ustat.h"
#include "uvers.h"
#include "x11.h"

#include "utterance/arithmetic.h"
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
    {.verb  = ",i",
     .desc  = "print information about the state of " U_ATTR_I U U_ATTR_NO_I,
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
    {.verb = "(", .desc = "start a list", .nargs = 1, .doit = u_beginlist},
    {.verb = ")", .desc = "end a list", .nargs = 1, .doit = u_endlist},
    {.verb = "<", .desc = "less than", .nargs = 2, .doit = u_lt},
    {.verb = ">", .desc = "greater than", .nargs = 2, .doit = u_gt},
    {.verb = "=", .desc = "equals", .nargs = 2, .doit = u_eq},
    {.verb  = "..",
     .desc  = "swap topmost items",
     .nargs = 2,
     .doit  = u_swap},
    {.verb = "2x", .desc = "duplicate", .nargs = 1, .doit = u_duplicate},
    {.verb  = "@",
     .desc  = "ask for a u-frame, representing the present",
     .nargs = 0,
     .doit  = u_uframe},
    {.verb  = "e",
     .desc  = "enter the u-frame, without fear",
     .nargs = 1,
     .doit  = u_enter},
    {.verb  = "+-",
     .desc  = "baptize the primitive, so it can be called by name",
     .nargs = 2,
     .doit  = u_baptize},
    {.verb = "!!",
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
    {.verb  = ",xx",
     .desc  = "salsa especial del dia con un poquitito de " U_ATTR_I "\"testing\"" U_ATTR_NO_I,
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
static uframe **now;

static int ndecimals(long n) {
    int ret = 1;
    while ((n = n / 10))
        ret++;
    return ret;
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

void u_init(void) {
    utterance *uttp;
    char *homeptr;

    ubjinit();

    homeptr = getenv("HOME");

    u_state.verbose = 1;
    
    if (homeptr) {
        asprintf(&u_state.history_file, "%s/" U_HISTORY_FILE, homeptr);
        using_history();
        read_history(u_state.history_file);
    } else {
        u_state.history_file = NULL;
        eprintf("$HOME not set, history won't be saved\n");
    }

    god = uhast_init();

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
}

char *read_line(void) {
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
    size_t ret;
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

void process_line(void) {
    ubject *up;
    utterance *uttp;
    char *vsaveptr, *msaveptr, *ssaveptr, *verb, *meth, *prevsaveptr, **strargs;
    int any, quotes;

    any = 0;

    if (!line)
        u_quit();

    quotes = line_count_quotes();

#if 0
    if (quotes) {
        if (quotes % 2) {
            eprintf("multi-line strings not supported (yet)\n");
            return;
        }

	
    }
#endif
    
    verb = strtok_r(line, U_DELIM, &vsaveptr);

    prevsaveptr = vsaveptr;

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
                    if (!strcmp((verb + 1), STATE->children[i]->statep->name)) {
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
		char *begin, *end;
                str.len  = strlen(verb); /* the \0 is compensated cleverly */
		str.bytes = ++verb;
                up = ubstantiate(STRING, &str);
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
                    uarg[i] = *(stakp - (1 + i));

                up = stakpush(curcmd->doit());
            }
            any = 1;
        }

        while ((meth = strtok_r(NULL, U_METH_DELIM, &msaveptr))) {
            stakpush(up->call(up, meth[0]));
        }

	prevsaveptr = vsaveptr;
    } while ((verb = strtok_r(NULL, U_DELIM, &vsaveptr)));

    if (!any)
        free_history_entry(remove_history(history_length - 1));

    if (*(stakp - 1) && up) {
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
    sa.sa_handler = &sigh;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
        exit(-1);
    }

    eprintf("\n  "U_ATTR_I U U_ATTR_NO_I " v.%ld\n\ntype ,h for help, ,q to quit.\n",
            U_VERS);
    while (1) {
        read_line();
        process_line();
    }
}

ubject *u_stats(void) {
    ubjstats();
    eprintf("\n " U_ATTR_I "ubstantiations, stroys, uframes" U_ATTR_NO_I "\n\n");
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
            eprintf(" "U_ATTR_I"(%1d)"U_ATTR_NO" %s\n", uttp->nargs, uttp->desc);
        else
            eprintf("     %s\n", uttp->desc);

        uttp++;
    }
}

ubject *u_help(void) {
    utterance *uttp;

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U "the canon" U_ATTR_NO "\n\n");

    eprintf(U_HELP_INTRO);

    eprintf(" " U_ATTR_WHITE U_ATTR_I U_ATTR_U "internal utterances" U_ATTR_NO
                                  "\n\n");

    /*"(will not change the state of the microcosm):\n\n"); */

    _print_utterances(utils);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U U
            "-language utterances" U_ATTR_NO "\n\n");

    _print_utterances(utterances);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U_ATTR_U "known ubjects" U_ATTR_NO
            "\n\n");

    for (int i = 0; i < nubjtypes; i++)
        eprintf(U_ATTR_I "%12s" U_ATTR_NO "   %s\n", ubjtypes[i]->name, ubjtypes[i]->desc);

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

    stakpop();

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

ubject *u_hexfmt(void) {
    INTEGER->fmt = INTEGER->_hexfmt;

    if (u_state.verbose)
	eprintf("hex, you say? fine!\n");
    
    return NULL;
}

ubject *u_decfmt(void) {
    INTEGER->fmt = INTEGER->_decfmt;

    if (u_state.verbose)
	eprintf("decimals it'll be, then.\n");

    return NULL;
}

ubject *u_verbose(void) {
    u_state.verbose = u_state.verbose ? 0 : 1;

    if (u_state.verbose)
	eprintf("reporting verbosely.\n");
    else
	eprintf("not reporting verbosely.\n");
    
    return NULL;
}
