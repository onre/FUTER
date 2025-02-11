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
#include "x11.h"

ubject *u_xx(void);

static uhast *god;

utterance utterances[] = {
    {.verb = "quit", .desc = "choose life", .nargs = 0, .doit = u_quit},
    {.verb  = "help",
     .desc  = "show this help",
     .nargs = 0,
     .doit  = u_help},
    {.verb  = "ps",
     .desc  = "print the stack contents",
     .nargs = 0,
     .doit  = u_printstak},
    {.verb = "+", .desc = "add", .nargs = 2, .doit = u_plus},
    {.verb = "-", .desc = "subtract", .nargs = 2, .doit = u_minus},
    {.verb = "*", .desc = "multiply", .nargs = 2, .doit = u_multiply},
    {.verb = "/", .desc = "divide", .nargs = 2, .doit = u_divide},
    {.verb = "%", .desc = "modulo", .nargs = 2, .doit = u_modulo},
    {.verb = ".", .desc = "pop the stack", .nargs = 1, .doit = u_pop},
    {.verb = "(", .desc = "start a list", .nargs = 1, .doit = u_pop},
    {.verb = ")", .desc = "end a list", .nargs = 1, .doit = u_pop},
    {.verb = "<", .desc = "less than", .nargs = 2, .doit = u_lt},
    {.verb = ">", .desc = "greater than", .nargs = 2, .doit = u_gt},
    {.verb = "=", .desc = "equals", .nargs = 2, .doit = u_eq},
    {.verb  = "~",
     .desc  = "swap topmost items",
     .nargs = 2,
     .doit  = u_swap},
    {.verb = "!", .desc = "duplicate", .nargs = 1, .doit = u_duplicate},
    {.verb = "back", .desc = "go back", .nargs = 1, .doit = u_back},
    {.verb  = "@",
     .desc  = "gives you a u-frame, representing how you perceive the "
              "present",
     .nargs = 0,
     .doit  = u_uframe},
    {.verb  = "enter",
     .desc  = "fearlessly enter the u-frame",
     .nargs = 1,
     .doit  = u_enter},
#if 0
    {.verb = "cross",
     .desc = "cross your hands and see what the transcendent gives you",
     .nargs = 1,
     .doit  = u_pray},
#endif
    {.verb  = "+-",
     .desc  = "baptize the primitive, so it can be called by name",
     .nargs = 2,
     .doit  = u_baptize},
    {.verb  = "!!",
     .desc  = "apostatize the primitive, stripping it of its name",
     .nargs = 1,
     .doit  = u_apostatize},
    {.verb  = "fmt",
     .desc  = "format a string, replacing # with representations",
     .nargs = 1,
     .doit  = u_fmt},
    {.verb  = "xx",
     .desc  = "menu del dia de la menu especial se llama \"testing\"",
     .nargs = 0,
     .doit  = u_xx},
    {0},
};


char *prompt, *promptfmt;

static char *line = (char *) NULL;

static utterance *curcmd;

ubject **stak, **stakp;

ubject **uarg;

ustat ustats;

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
    eprintf("%-20s%-10s", up->str(up), up->type->name);
}

void u_init(void) {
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

size_t nuframe(uframe **uf) {
    static unteger nth;
    size_t ret;
    ustats.nuframes++;

    (*uf)        = calloc(1, sizeof(uframe));

    ret          = sizeof(uframe);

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

    return ret;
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
     */

    do {
        meth   = strtok_r(verb, U_METH_DELIM, &msaveptr);

        curcmd = 0;
        uttp   = utterances;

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
                up = ubstantiate(INTEGER, &l, 0);
            } else if (verb[0] == U_IMM_STR_DELIM) {
                l  = strlen(verb); /* the \0 is compensated cleverly */
                up = ubstantiate(STRING, ++verb, l);
                verb--;
            } else if (uhast_got(god, verb) == UHAST_OK) {
                uhastent *entp;
                entp = uhast_get(god, verb);
                up   = (ubject *) entp->data;
            } else {
                eprintf("%s?\n", verb);
                continue;
            }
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
        }

        while ((meth = strtok_r(NULL, U_METH_DELIM, &msaveptr))) {
            stakpush(up->call(up, meth[0]));
        }

    } while ((verb = strtok_r(NULL, U_DELIM, &vsaveptr)));

    if (*(stakp - 1) && up) {
        uidentify(*(stakp - 1));
        eprintf("\n");
    }
}

void u_repl(void) {
    while (1) {
        read_line();
        process_line();
    }
}

void u_stats(void) {
    ubjstats();
    eprintf(":>\n:> UBSTANTIATIONS, STROYS ETC\n");
    eprintf(":> %8d ubstantiations %8d stroys\n", ustats.ubstantiations,
            ustats.stroys);
    eprintf(":> %8d nuframes       %8d olframes\n", ustats.nuframes,
            ustats.olframes);
}

ubject *u_quit(void) {
    u_stats();
    eprintf("\nsee you! ([si: 'ju:])\n\n");
    exit(0);
}

ubject *u_help(void) {
    utterance *uttp;

    uttp = utterances;

    eprintf("\n");
    eprintf("there is an infinitely deep stack. there is also a god. "
            "only the primitives god\n");
    eprintf("knows by name can survive outside the stack.\n\n");
    eprintf("immediate integers can be entered as is, immediate "
            "strings should begin with an\n");
    eprintf("apostrophe (') character. good luck.\n");

    eprintf("\ninternal utterances:\n\n");

    while (uttp->verb) {
        eprintf(" %6s", uttp->verb);

        if (uttp->nargs)
            eprintf(" (%1d) %s\n", uttp->nargs, uttp->desc);
        else
            eprintf("     %s\n", uttp->desc);

        uttp++;
    }

    eprintf("\nobject types:\n\n");

    for (int i = 0; i < nubjtypes; i++)
        eprintf(" %-9s  %s\n", ubjtypes[i]->name, ubjtypes[i]->desc);

    eprintf("\n");
    return NULL;
}

ubject *u_printstak(void) {
    ubject **up;
    char *fmt1, *fmt2;

    if (!nstak()) {
        eprintf("stak is devoid of primitives.\n");
        return NULL;
    }

    up = stakp - 1;

    asprintf(&fmt1, "[%%%dld]: ", ndecimals(nstak()));
    asprintf(&fmt2, " %%%dld : ", ndecimals(nstak()));

    while (up >= stak) {
        if (up == stakp - 1)
            eprintf(fmt1, up - stak);
        else
            eprintf(fmt2, up - stak);
        uidentify(*up);
        eprintf("\n");
        up--;
    }

    return NULL;
}

ubject *u_plus(void) {
    ubject *up;
    long l;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) + uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l, 0);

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
    up = ubstantiate(INTEGER, &l, 0);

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
    up = ubstantiate(INTEGER, &l, 0);

    stakpop();
    stakpop();

    return up;
}

ubject *u_divide(void) {
    ubject *up;
    long l;

    if (!uarg[1]->val(uarg[1]))
        return &udivby0;

    if (uarg[0]->type != INTEGER || uarg[1]->type != INTEGER)
        return &ucant;

    l  = uarg[1]->val(uarg[1]) / uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l, 0);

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

    up = ubstantiate(INTEGER, &l, 0);

    stakpop();
    stakpop();

    return up;
}

ubject *u_pop(void) {
    uidentify(uarg[0]);
    eprintf("\n");

    stakpop();

    return NULL;
}

ubject *u_integer(void) {
    ubject *up;
    long l;

    l  = uarg[0]->val(uarg[0]);
    up = ubstantiate(INTEGER, &l, 0);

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

    usz = nuframe(&ufp);
    up  = ubstantiate(UFRAME, ufp, usz);

    olframe(uarg[0]->ufp);

    return up;
}

ubject *u_uframe(void) {
    ubject *up;
    uframe *ufp;
    size_t usz;

    usz = nuframe(&ufp);

    up  = ubstantiate(UFRAME, ufp, usz);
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

    ents      = (uhastent **) uhast_dump(god);

    if (!ents)
        return NULL;

    while (ents[n] != NULL) {
        eprintf(" >> ");
        up = ((ubject *) (ents[n])->data);
        if (up)
            uidentify(up);
        eprintf("\n");
        n++;
    };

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
    ubject *up;
    char *strp, *ubjstrbuf, *origfmtstr, *outbuf, *outbufp;
    size_t alloc;

    if (uarg[0]->type != STRING)
        return &ufmt;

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

    up = ubstantiate(STRING, outbuf, alloc);

    free(outbuf);

    return up;
}
