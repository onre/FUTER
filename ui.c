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
#include "ubject.h"
#include "ustat.h"

utterance utterances[] = {
    {.verb  = "quit",
     .desc  = "choose life",
     .nargs = 0,
     .doit  = ui_quit},
    {.verb  = "help",
     .desc  = "show this help",
     .nargs = 0,
     .doit  = ui_help},
    {.verb  = "ps",
     .desc  = "print the stack contents",
     .nargs = 0,
     .doit  = ui_printstak},
    {.verb = "b", .desc = "go back", .nargs = 1, .doit = ui_back},
    {.verb = "+", .desc = "add", .nargs = 2, .doit = ui_plus},
    {.verb = "-", .desc = "subtract", .nargs = 2, .doit = ui_minus},
    {.verb = "*", .desc = "multiply", .nargs = 2, .doit = ui_multiply},
    {.verb = "/", .desc = "divide", .nargs = 2, .doit = ui_divide},
    {.verb = "%", .desc = "modulo", .nargs = 2, .doit = ui_modulo},
    {.verb  = ".",
     .desc  = "pop off the top stack item",
     .nargs = 1,
     .doit  = ui_pop},
    {.verb = "x",
     .desc = "cross your hands and see what the transcendent gives you",
     .nargs = 1,
     .doit  = ui_pray},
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

#if 0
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
#endif

static ubject *stakpop(void) {
    ubject *ret;

    if (!nstak()) {
        return &ustackunder;
    }

    stakp--;
    ret = *stakp;
    return ret;
}

static ubject *stakpush(ubject *up) {
    /* uitem *up; */

    if (!up)
        return NULL;

    if (nstak() > STAKMAX) {
        return &ustackover;
    }

    *stakp = up;
    stakp++;
    return up;
}

static inline int nstak(void) { return stakp - stak; }

static void uidentify(ubject *up) { eprintf("%s", up->str(up)); }

void ui_init(void) {
    uframes = malloc(sizeof(uframe *) * UFRAMES);
    memset(&ustats, 0, sizeof ustats);

    uarg  = malloc(sizeof(ubject *) * UARGS);
    stak  = malloc(sizeof(ubject *) * STAKMAX);
    stakp = stak;

    memset(uarg, 0, sizeof(ubject *) * UARGS);
    memset(stak, 0, sizeof(ubject *) * STAKMAX);

    prompt    = malloc(UI_MAX_PROMPT_LEN);
    promptfmt = malloc(UI_MAX_PROMPT_LEN);

    memset(prompt, 0, UI_MAX_PROMPT_LEN);
    memset(promptfmt, 0, UI_MAX_PROMPT_LEN);

    strcpy(promptfmt, "%d:> ");

#if 0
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
#endif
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

    (*uf)->uarg = malloc(sizeof(ubject *) * UARGS);
    memcpy((*uf)->uarg, uarg, sizeof(ubject *) * UARGS);
    (*uf)->stak = malloc(sizeof(ubject *) * STAKMAX);
    memset((*uf)->stak, 0, sizeof(ubject *) * STAKMAX);
    (*uf)->stakp = (*uf)->stak + (stakp - stak);

#if 0
    for (int i = 0; i < (stakp - stak); i++)
        if (stak[i])
            (*uf)->stak[i] = ucopy(stak[i]);
        else {
            (*uf)->stak[i] = malloc(sizeof(uitem));
            memset((*uf)->stak[i], 0, sizeof(uitem));
        }
#endif

    (*uf)->curcmd = curcmd;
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
                /* up = stakpush(uinit(U_INT, (void *) l, NULL)); */
                up = ubstantiate(INTEGER);
                up->assign(up, &l);
            } else {
                /* up = stakpush(uinit(U_STR, verb, NULL)); */
                up = ubstantiate(STRING);
                l  = strlen(verb) + 1;
                up->setlen(up, l);
                up->assign(up, verb);
            }
            stakpush(up);
            free(strp);

        } else {
            memset(uarg, 0, UARGS * sizeof(ubject *));

            if (nstak() < curcmd->nargs) {
                up = stakpush(&ustackunder);

            } else {
                for (int i = 0; i < curcmd->nargs; i++)
                    uarg[i] = stakpop();

                up = stakpush(curcmd->doit());

                for (int i = 0; i < UARGS; i++)
                    if (uarg[i])
                        uarg[i]->stroy(uarg[i]);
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

ubject *ui_quit(void) {
    eprintf("See you!\n");
    eprintf(" %d uinits %d stroys %d nuframes\n", ustats.uinits,
            ustats.stroys, ustats.nuframes);
    exit(0);
}

ubject *ui_help(void) {
    utterance *uttp;

    uttp = utterances;

    eprintf("internal utterances:\n\n");
    while (uttp->verb) {
        eprintf(" %6s", uttp->verb);

        if (uttp->nargs)
            eprintf(" (%1d) %s\n", uttp->nargs, uttp->desc);
        else
            eprintf("     %s\n", uttp->desc);

        uttp++;
    }

    return NULL;
}

ubject *ui_identify(void) {
    scope_print_identification();
    return &udone;
}

ubject *ui_screenshot(void) {
    if (!send_cmd(CPL_CMD_QUERY_PRINT)) {
        read_to_print_buffer();
        return &uwin;
    } else {
        return &ufail;
    }
}

ubject *ui_printstak(void) {
    ubject **up;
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

ubject *ui_plus(void) {
    ubject *up;
    long l;

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]) + uarg[1]->val(uarg[1]);
    up->assign(up, &l);

    return up;
}

ubject *ui_minus(void) {
    ubject *up;
    long l;

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]) - uarg[1]->val(uarg[1]);
    up->assign(up, &l);

    return up;
}

ubject *ui_multiply(void) {
    ubject *up;
    long l;

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]) * uarg[1]->val(uarg[1]);
    up->assign(up, &l);

    return up;
}

ubject *ui_divide(void) {
    ubject *up;
    long l;

    if (!uarg[1]->val(uarg[1]))
        return &udivby0;

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]) * uarg[1]->val(uarg[1]);
    up->assign(up, &l);

    return up;
}

ubject *ui_modulo(void) {
    ubject *up;
    long l;

    if (!uarg[0]->val(uarg[0]) || !uarg[1]->val(uarg[1]))
        l = 0;
    else
        l = uarg[0]->val(uarg[0]) % uarg[1]->val(uarg[1]);

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]) * uarg[1]->val(uarg[1]);
    up->assign(up, &l);

    return up;
}

ubject *ui_pop(void) { return NULL; }

ubject *ui_integer(void) {
    ubject *up;
    long l;

    up = ubstantiate(INTEGER);
    l  = uarg[0]->val(uarg[0]);
    up->assign(up, &l);

    return up;
}

ubject *ui_back(void) {
    int n;

    n = uarg[0]->val(uarg[0]);

    olframe(uframes[n]);

    return NULL;
}

ubject *ui_pray(void) { return NULL; }
