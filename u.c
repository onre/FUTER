/**
 * u.c: the u (['ju:]) language.
 */

#include "flucky-luke.h"

#include "hpgl.h"
#include "mem.h"
#include "serial.h"
#include "ubject.h"
#include "u.h"
#include "ustat.h"
#include "uvers.h"
#include "x11.h"

ubject *u_xx(void);

static uhast *god;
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
    {.verb  = ",h",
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
    {.verb  = ",xx",
     .desc  = "menu del dia de la menu especial se llama " U_ATTR_I "\"testing\"" U_ATTR_NO_I,
     .nargs = 0,
     .doit  = u_xx},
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
    {.verb = "!", .desc = "duplicate", .nargs = 1, .doit = u_duplicate},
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
    {.verb  = "\\/",
     .desc  = "raise arms towards heaven, asking for the "
              "transcendent to help",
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
    {0},
};


char *prompt, *promptfmt;

static char *line = (char *) NULL;

static utterance *curcmd;

ubject **stak, **stakp;

ubject **uarg;

ustat ustats;

static u_repl_state u_state;

static uframe **uframes;
static int nuframes;
static uframe **now;

static int ndecimals(long n) {
    int ret = 1;
    while ((n = n / 10))
        ret++;
    return ret;
}

static ubject *stakpop(void) {
    ubject *up;

    if (!nstak())
        return &ustackunder;

    up = *--stakp;
    up->refs--;
    return up;
}

static ubject *stakpush(ubject *up) {
    if (!up)
        return NULL;

    if (nstak() > STAKMAX)
        return &ustackover;

    up->refs++;

    *stakp++ = up;
    return up;
}

static inline int nstak(void) { return stakp - stak; }

static void uidentify(ubject *up) {
    eprintf("%-40s" U_ATTR_I "%-14s" U_ATTR_NO_I, up->pretty(up),
            up->type->name);
}

void u_init(void) {
    char *homeptr;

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

void process_line(void) {
    ubject *up;
    utterance *uttp;
    char *vsaveptr, *msaveptr, *verb, *meth;
    int any;

    any = 0;

    if (!line)
        u_quit();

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
        eprintf(" %6s", uttp->verb);

        if (uttp->nargs)
            eprintf(" (%1d) %s\n", uttp->nargs, uttp->desc);
        else
            eprintf("     %s\n", uttp->desc);

        uttp++;
    }
}

ubject *u_help(void) {
    utterance *uttp;

    eprintf("\n" U_ATTR_WHITE U_ATTR_I " the canon" U_ATTR_NO "\n\n");

    eprintf(U_HELP_INTRO);

    eprintf(U_ATTR_WHITE U_ATTR_I " internal utterances" U_ATTR_NO
                                  "\n\n");

    /*"(will not change the state of the microcosm):\n\n"); */

    _print_utterances(utils);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I U
            "-language utterances" U_ATTR_NO "\n\n");

    _print_utterances(utterances);

    eprintf("\n " U_ATTR_WHITE U_ATTR_I "known ubjects" U_ATTR_NO
            "\n\n");

    for (int i = 0; i < nubjtypes; i++)
        eprintf("%9s   %s\n", ubjtypes[i]->name, ubjtypes[i]->desc);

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

ubject *u_plus(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) + uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    stakpop();
    stakpop();

    return up;
}

ubject *u_minus(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[0]->val(uarg[0]) - uarg[1]->val(uarg[1]);
    up = ubstantiate(INTEGER, &l);

    stakpop();
    stakpop();

    return up;
}

ubject *u_multiply(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[0]->val(uarg[0]) * uarg[1]->val(uarg[1]);
    up = ubstantiate(INTEGER, &l);

    stakpop();
    stakpop();

    return up;
}

ubject *u_divide(void) {
    ubject *up;
    long l;

    if (!uarg[0]->val(uarg[0]))
        return &udivby0;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) / uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l);

    stakpop();
    stakpop();

    return up;
}

ubject *u_modulo(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    if (!uarg[1]->val(uarg[1]) || !uarg[0]->val(uarg[0]))
        l = 0;
    else
        l = uarg[1]->val(uarg[1]) % uarg[0]->val(uarg[0]);

    up = ubstantiate(INTEGER, &l);

    stakpop();
    stakpop();

    return up;
}

ubject *u_pop(void) {
    if (u_state.verbose) {
        eprintf("!    ");
        uidentify(uarg[0]);
        eprintf("\n");
    }

    stakpop();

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

ubject *u_baptize(void) {
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);
    up   = uarg[1]->copy(uarg[1]);

    if (uhast_set(god, keyp, up, sizeof(ubject)) != UHAST_OK)
        return &ufail;

    return NULL;
}

ubject *u_apostatize(void) {
    uhastent *entp;
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);

    if (uhast_got(god, keyp) != UHAST_OK)
        return &unotfound;

    entp = uhast_get(god, keyp);

    stakpush(((ubject *) entp->data)->copy((ubject *) entp->data));

    uhast_clear_entry(entp);

    up = stakpop();

    return up;
}

ubject *u_pray(void) {
    ubject *up;
    char *keyp;

    if (!god)
        NOPE("nietzsche?!?!");

    keyp = uarg[0]->str(uarg[0]);

    if (uhast_got(god, keyp) != UHAST_OK)
        return &unotfound;

    up = stakpop();
    stakpush((ubject *) uhast_get(god, keyp)->data);

    return up;
}

ubject *u_enter(void) {
    ubject *up;
    uframe *ufp;
    size_t usz;

    if (uarg[0]->type != UFRAME)
        return &ucant;

    nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp);

    olframe(uarg[0]->uframep);

    return up;
}

ubject *u_uframe(void) {
    ubject *up;
    uframe *ufp;
    size_t usz;

    nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp);
    return up;
}

ubject *u_beginlist(void) { return NULL; }
ubject *u_endlist(void) { return NULL; }

ubject *u_swap(void) {
    ubject *up, *vp;

    up = stakpop();
    vp = stakpop();
    stakpush(up);

    return vp;
}

ubject *u_xx(void) {
    uhastent **ents;
    uhast *uhastp;
    ubject *up;
    unteger n = 0;

    return NULL;
}

ubject *u_duplicate(void) {
    ubject *up;

    up = uarg[0]->copy(uarg[0]);
    return up;
}

ubject *u_lt(void) {
    return (uarg[1]->val(uarg[1]) < uarg[0]->val(uarg[0])) ? &uis
                                                           : &uisnt;
}

ubject *u_gt(void) {
    return (uarg[1]->val(uarg[1]) > uarg[0]->val(uarg[0])) ? &uis
                                                           : &uisnt;
}

ubject *u_eq(void) {
    return (uarg[1]->val(uarg[1]) == uarg[0]->val(uarg[0])) ? &uis
                                                            : &uisnt;
}

ubject *u_fmt(void) {
    ubject **ups, **upsp, *upspp;
    ubjstring str;
    ubject *up;
    char *strp, *ubjstrbuf, *origfmtstr, *outbuf, *outbufp;
    size_t alloc;

    if (uarg[0]->type != STRING)
        return &ubadfmt;

    stakpop();

    ups        = calloc(16, sizeof(ubject *));
    upsp       = ups;

    strp       = uarg[0]->str(uarg[0]);
    origfmtstr = strp;
    alloc      = 0;

    do {
        if (*strp == '#') {
            size_t n;
            *upsp = stakpop();
            if (!*upsp) {
                free(ups);
                return &ustackunder;
            }

            ubjstrbuf = (*upsp)->str(*upsp);
            for (n = 0; n < 1024; n++)
                if (*ubjstrbuf + n)
                    alloc++;
            upsp++;
        } else {
            alloc++;
        }
        strp++;
    } while (*strp != 0);

    outbuf  = calloc(1, alloc);
    outbufp = outbuf;
    upsp    = ups;

    while (*origfmtstr) {
        if (*origfmtstr == '#') {
            ubjstrbuf = (*upsp)->str(*upsp);
            while (*ubjstrbuf)
                *outbufp++ = *ubjstrbuf++;
            origfmtstr++;
            upsp++;
        } else {
            *outbufp++ = *origfmtstr++;
        }
    }

    free(ups);

    str.len = alloc;
    str.bytes = outbuf;
    
    up = ubstantiate(STRING, &str);

    free(outbuf);

    return up;
}

ubject *u_hexfmt(void) {
    INTEGER->fmt = INTEGER->_hexfmt;

    return NULL;
}

ubject *u_decfmt(void) {
    INTEGER->fmt = INTEGER->_decfmt;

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
