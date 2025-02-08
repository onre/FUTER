#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "flucky-luke.h"
#include "hpgl.h"
#include "x11.h"
#include "serial.h"
#include "ui.h"

utterance utterances[] = {
    {.verb    = "quit",
     .desc    = "choose life",
     .nargs   = 0,
     .handler = ui_quit},
    {.verb    = "help",
     .desc    = "show this help",
     .nargs   = 0,
     .handler = ui_help},
    {.verb = "+", .desc = "add", .nargs = 2, .handler = ui_plus},
    {.verb = "-", .desc = "subtract", .nargs = 2, .handler = ui_minus},
    {.verb    = "*",
     .desc    = "multiply",
     .nargs   = 2,
     .handler = ui_multiply},
    {.verb = "/", .desc = "divide", .nargs = 2, .handler = ui_divide},
    {.verb    = "%",
     .desc    = "calculate the modulo",
     .nargs   = 2,
     .handler = ui_modulo},
    {.verb    = ".",
     .desc    = "pop off the top stack item",
     .nargs   = 1,
     .handler = ui_pop},
    {.verb = "x",
     .desc = "cross your hands and see what the transcendent gives you",
     .nargs   = 1,
     .handler = ui_pray},
    {.verb    = "ps",
     .desc    = "print the stack contents",
     .nargs   = 0,
     .handler = ui_printstak},
    {.verb = "b", .desc = "go back", .nargs = 1, .handler = ui_back},
    {0},
};

char *prompt, *promptfmt;

static char *line = (char *) NULL;

static utterance *curcmd;

uitem udone, uwin, ufail, ustackover, ustackunder, udivby0, uoutof;

uitem **stak, **stakp;

uitem **uarg;

ustat ustats;

uitemt uitemts[] = {
    {.name = "state", .tostr = 0, .toint = 0},
    {.name = "integer", .tostr = 0, .toint = 0},
    {.name = "string", .tostr = 0, .toint = 0},
    {.name = "hpgl", .tostr = 0, .toint = 0},
    {.name = "trace", .tostr = 0, .toint = 0},
    {.name = "setupnode", .tostr = 0, .toint = 0},
    {0},
};

static uframe **uframes;
static int nuframes;
static uframe **now;

static uitem *ucopy(uitem *srcp) {
    uitem *dstp;

    dstp = malloc(sizeof(uitem));

    memcpy(dstp, srcp, sizeof(uitem));

    if (srcp->name)
        dstp->name = strdup(srcp->name);
    if (UITEM_ISINT(srcp))
        dstp->val = srcp->val;
    else if (UITEM_ISSTR(srcp))
        dstp->strp = strdup(srcp->strp);
    /* TODO: these don't work like this in reality */
    else if (UITEM_ISOBJ(srcp))
        dstp->objp = strdup(srcp->objp);

    return dstp;
}

static uitem *uinit(uitemt *type, void *data, char *name) {
    uitem *up;

    ustats.uinits++;

    up = malloc(sizeof(uitem));

    memset(up, 0, sizeof(uitem));

    up->type = type;

    if (name)
        up->name = strdup(name);

    if (data) {
        if (type == &uitemts[UITEM_INT])
            up->val = (long) data;
        else if (type == &uitemts[UITEM_STR])
            up->strp = strdup((char *) data);
    }

    return up;
}

static uitem *uinitfree(uitemt *type, void *data, char *name) {
    uitem *up;

    up = uinit(type, data, name);

    if (data)
        free(data);
    if (name)
        free(name);

    return up;
}

static void stroy(uitem *u) {
    if (UITEM_ISSTATE(u)) {
        return;
    }

    ustats.stroys++;

    if (UITEM_ISSTR(u) && u->strp)
        free(u->strp);
    else if (UITEM_ISOBJ(u) && u->objp)
        free(u->objp);

    if (u->name)
        free(u->name);

    free(u);
}

static uitem *stakpop(void) {
    uitem *ret;

    if (!nstak()) {
        return &ustackunder;
    }

    stakp--;
    ret = *stakp;
    return ret;
}

static uitem *stakpush(uitem *u) {
    uitem *up;

    if (!u)
        return NULL;

    if (nstak() > STAKMAX) {
        return &ustackover;
    }

    *stakp = u;
    stakp++;
    up = u;
    return up;
}

static inline int nstak(void) { return stakp - stak; }

static void uidentify(uitem *u) {
    if (UITEM_ISSTATE(u)) {
        eprintf("=> %s", u->name);
    } else if (UITEM_ISINT(u)) {
        eprintf("%ld", u->val);
    } else if (UITEM_ISSTR(u)) {
        if (strlen(u->strp))
            eprintf("\"%s\"", u->strp);
        else
            eprintf("\"\"");
    } else if (UITEM_ISOBJ(u)) {
        eprintf("<OBJ>");
    }
}

void ui_init(void) {
    uframes = malloc(sizeof(uframe *) * UFRAMES);
    memset(&ustats, 0, sizeof ustats);

    uarg  = malloc(sizeof(uitem *) * UARGS);
    stak  = malloc(sizeof(uitem *) * STAKMAX);
    stakp = stak;

    memset(uarg, 0, sizeof(uitem *) * UARGS);
    memset(stak, 0, sizeof(uitem *) * STAKMAX);

    prompt    = malloc(UI_MAX_PROMPT_LEN);
    promptfmt = malloc(UI_MAX_PROMPT_LEN);

    memset(prompt, 0, UI_MAX_PROMPT_LEN);
    memset(promptfmt, 0, UI_MAX_PROMPT_LEN);

    strcpy(promptfmt, "%d:> ");

    memset(&udone, 0, sizeof(uitem));
    memset(&ufail, 0, sizeof(uitem));
    memset(&uwin, 0, sizeof(uitem));
    memset(&ustackover, 0, sizeof(uitem));
    memset(&ustackunder, 0, sizeof(uitem));
    memset(&udivby0, 0, sizeof(uitem));
    memset(&uoutof, 0, sizeof(uitem));

    udone.type       = U_STATE;
    uwin.type        = U_STATE;
    ufail.type       = U_STATE;
    ustackover.type  = U_STATE;
    ustackunder.type = U_STATE;
    udivby0.type     = U_STATE;
    uoutof.type      = U_STATE;

    udone.name       = "finished";
    uwin.name        = "success";
    ufail.name       = "failure";
    ustackover.name  = "stack overflow";
    ustackunder.name = "stack underflow";
    udivby0.name     = "division by zero";
    uoutof.name      = "out of data";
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
    ustats.nuframes++;

    (*uf)       = malloc(sizeof(uframe));

    (*uf)->uarg = malloc(sizeof(uitem *) * UARGS);
    memcpy((*uf)->uarg, uarg, sizeof(uitem *) * UARGS);
    (*uf)->stak = malloc(sizeof(uitem *) * STAKMAX);
    memset((*uf)->stak, 0, sizeof(uitem *) * STAKMAX);
    (*uf)->stakp = (*uf)->stak + (stakp - stak);

    for (int i = 0; i < (stakp - stak); i++)
        if (stak[i])
            (*uf)->stak[i] = ucopy(stak[i]);
        else {
            (*uf)->stak[i] = malloc(sizeof(uitem));
            memset((*uf)->stak[i], 0, sizeof(uitem));
        }

    (*uf)->curcmd = curcmd;
}

void olframe(uframe *uf) {
    uarg   = uf->uarg;
    stak   = uf->stak;
    stakp  = uf->stakp;
    curcmd = uf->curcmd;
}

void process_line(void) {
    uitem *up;
    utterance *uttp;
    char *saveptr, *verb;

    if (!line)
        ui_quit();

    verb = strtok_r(line, UI_DELIM, &saveptr);

    up   = NULL;

    if (!verb)
        return;

    do {
        curcmd = 0;
        uttp   = utterances;

        if (strlen(verb) == 1) {
            while (uttp->verb) {
                if (verb[0] == uttp->shorthand) {
                    curcmd = uttp;
                    break;
                }
                uttp++;
            }
        } else {
            while (uttp->verb) {
                if (!strcmp(verb, uttp->verb)) {
                    curcmd = uttp;
                    break;
                }
                uttp++;
            }
        }

        nuframe(&uframes[nuframes]);
        nuframes++;
        if (nuframes == UFRAMES)
            nuframes = 0;


        if (!curcmd) {
            long l;
            char *strp;
            char *endp = 0;

            strp       = strdup(verb);

            l          = strtol(strp, &endp, 0);

            if (!*endp) {
                up = stakpush(uinit(U_INT, (void *) l, NULL));
            } else {
                up = stakpush(uinit(U_STR, verb, NULL));
            }
            free(strp);

        } else {
            memset(uarg, 0, UARGS * sizeof(uitem *));

            if (nstak() < curcmd->nargs) {
                up = stakpush(&ustackunder);

            } else {
                for (int i = 0; i < curcmd->nargs; i++)
                    uarg[i] = stakpop();

                up = stakpush(curcmd->handler());

                for (int i = 0; i < UARGS; i++)
                    if (uarg[i])
                        stroy(uarg[i]);
                    else
                        break;
            }
        }

    } while ((verb = strtok_r(NULL, UI_DELIM, &saveptr)));

    if (*(stakp - 1) && up) {
        uidentify(*(stakp - 1));
        eprintf("\n");
    }
}

void ui_loop(void) {
    while (1) {
        read_line();
        process_line();
    }
}

uitem *ui_quit(void) {
    eprintf("See you!\n");
    eprintf(" %d uinits %d stroys %d nuframes\n", ustats.uinits,
            ustats.stroys, ustats.nuframes);
    exit(0);
}

uitem *ui_help(void) {
    utterance *uttp;

    uttp = utterances;

    eprintf("internal utterances:\n\n");
    while (uttp->verb) {
        eprintf(" %-13s", uttp->verb);

        if (uttp->nargs)
            eprintf("  %1d    %s\n", uttp->nargs, uttp->desc);
        else
            eprintf("       %s\n", uttp->desc);

        uttp++;
    }

    return NULL;
}

uitem *ui_identify(void) {
    scope_print_identification();
    return &udone;
}

uitem *ui_screenshot(void) {
    if (!send_cmd(CPL_CMD_QUERY_PRINT)) {
        read_to_print_buffer();
        return &uwin;
    } else {
        return &ufail;
    }
}

uitem *ui_printstak(void) {
    uitem **up;
    static int frame;

    frame = 0;

    if (!nstak()) {
        eprintf("Stak is empty.\n");
        return NULL;
    }

    up = stakp - 1;

    while (up >= stak) {
        eprintf("%2d: [ ", frame);
        uidentify(*up);
        eprintf(" ]%s\n", frame ? "" : " <- top");
        up--;
        frame++;
    }

    return NULL;
}

uitem *ui_plus(void) {
    long ret;

    if (!UISINT(uarg[0]) || !UISINT(uarg[1]))
        return &ufail;

    ret = uarg[0]->val + uarg[1]->val;

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_minus(void) {
    long ret;

    if (!UISINT(uarg[0]) || !UISINT(uarg[1]))
        return &ufail;

    ret = uarg[0]->val - uarg[1]->val;

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_multiply(void) {
    long ret;

    if (!UISINT(uarg[0]) || !UISINT(uarg[1]))
        return &ufail;

    ret = uarg[0]->val * uarg[1]->val;

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_divide(void) {
    long ret;

    if (!UISINT(uarg[0]) || !UISINT(uarg[1]))
        return &ufail;

    if (!uarg[1]->val)
        return &udivby0;

    ret = uarg[0]->val / uarg[1]->val;

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_modulo(void) {
    long ret;

    if (!UISINT(uarg[0]) || !(UISINT(uarg[1])))
        return &ufail;

    if (!uarg[0]->val || !uarg[1]->val)
        ret = 0;
    else
        ret = uarg[0]->val % uarg[1]->val;

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_pop(void) { return NULL; }

uitem *ui_integer(void) {
    long ret;

    ret = uarg[0]->strp[0];

    return uinit(U_INT, (void *) ret, NULL);
}

uitem *ui_chop(void) {
    int len;
    char c[2], *p;

    memset(c, 0, 2);

    if (!UISSTR(uarg[0]))
        return &ufail;

    len = strlen(uarg[0]->strp);

    if (!len)
        return &uoutof;

    p    = strndup(uarg[0]->strp, len - 1);

    c[0] = uarg[0]->strp[len - 1];

    stakpush(uinit(U_STR, (void *) c, NULL));

    return uinitfree(U_STR, (void *) p, NULL);
}

uitem *ui_back(void) {
    int n;

    n = uarg[0]->val;

    olframe(uframes[n]);

    return NULL;
}

uitem *ui_pray(void) { return NULL; }
