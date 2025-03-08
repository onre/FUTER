#include "flucky-luke.h"
#include "hpgl.h"
#include "mem.h"
#include "scaler.h"

#ifndef DEBUG
#ifdef dprintf
#undef debugprintf
#define debugprintf(...)
#endif
#endif

char *filep;
char *hpglp;
char *hpglendp;

point p1, p2, w1, w2, pd1, pd2, curp;
int16_t xmin, xmax, ymin, ymax, w, h;

pen *current_pen;

pen pens[] = {
    {.index = 0, .name = "transparent", .argb = 0},
    {.index = 1, .name = "pen 1", .argb = 0x00ff00},
    {.index = 2, .name = "pen 2", .argb = 0x00ffff},
    {.index = 3, .name = "pen 3", .argb = 0x4040ff},
    {.index = 4, .name = "pen 4", .argb = 0xff00ff},
    {.index = 5, .name = "pen 5", .argb = 0x00ffff},
    {.index = 6, .name = "pen 6", .argb = 0xffff00},
    {.index = 7, .name = "pen 7", .argb = 0xf0f0f0},
};

path **paths;
int npaths;

label **labels;
int nlabels;

command commands[] = {
    /* reset most parameters */
    {.mnemonic = "DF", .handler = cmd_defaults},
    /* reset all parameters */
    {.mnemonic = "IN", .handler = cmd_initialize},
    /* set p1 and p2 */
    {.mnemonic = "IP", .handler = cmd_input_p1_p2},
    /* set window size */
    {.mnemonic = "IW", .handler = cmd_input_window},
    /* print a label */
    {.mnemonic = "LB", .handler = cmd_label},
    /* pen down, move to every x,y that follows */
    {.mnemonic = "PD", .handler = cmd_pen_down},
    /* pen up, ditto */
    {.mnemonic = "PU", .handler = cmd_pen_up},
    /* rotate coordinate system */
    {.mnemonic = "RO", .handler = cmd_rotate},
    /* set max and min for x and y */
    {.mnemonic = "SC", .handler = cmd_scale},
    /* character slant */
    {.mnemonic = "SL", .handler = not_implemented},
    /* pen selection */
    {.mnemonic = "SP", .handler = cmd_select_pen},
    /* relative character size setting */
    {.mnemonic = "SR", .handler = not_implemented},
    0};

/**
 * commands to implement:
 *
 * IN			initialize
 * DF			default
 * IP x,y(,x,y)		input p1 (p2)
 * IW x,y,x,y		input window
 * LB str		label
 * PD x,y(...)		pen down
 * PU x,y(...)		pen up
 * RO n			rotate coordinate system
 * SC x,y,x,y(,t(,l,b))	scale
 * SL tantheta		character slant
 * SP pennumber		select pen
 * SR w,h		relative character size
 *
 */

/**
 * regarding the font situation:
 *
 *> The default designated standard font is the Stick font, and uses
 *> symbol set 277 (Roman-8).
 *
 */

void hpgl_init(void) {
    xmin = xmax = ymin = ymax = 0;

    filep = hpglp = hpglendp = 0;

    current_pen              = &pens[0];

    memset(&p1, 0, sizeof p1);
    memset(&p2, 0, sizeof p2);
    memset(&w1, 0, sizeof w1);
    memset(&w2, 0, sizeof w2);

    curp.x = curp.y = pd1.x = pd1.y = pd2.x = pd2.y = -1;

    paths   = malloc(256 * sizeof(path *));

    npaths  = 0;

    labels  = malloc(256 * sizeof(label *));

    nlabels = 0;
}

void hpgl_parse(char *inp, int len) {
    command *curcmdp;
    int state, err;

    hpglp    = inp;
    hpglendp = hpglp + len;

    state    = STATE_INSN;

    do {
        err = read_insn(&curcmdp);
        if (!err)
            curcmdp->handler(curcmdp);
    } while (err != STATE_EOF);

    eprintf("bounds:\t(%d, %d) (%d, %d)\n", pd1.x, pd1.y, pd2.x, pd2.y);
}

void hpgl_set_scaler(scaler_state *scaler) {
    if (pd2.x && pd2.y)
        scaler_set_in(scaler, pd2.x + 64, pd2.y + 64);
    else
        eprintf(
            "hpgl_set_scaler(): can't set scaler, no bounds known yet\n");
}

int hpgl_read_file(char *path) {
    int fd;
    struct stat *st;
    ssize_t len;

    hpgl_init();

    fd = open(path, O_RDONLY);

    if (!fd) {
        perror("open");
        return -1;
    }

    st = malloc(sizeof(struct stat));

    if (fstat(fd, st)) {
        perror("fstat");
        return -1;
    }

    len = st->st_size;

    free(st);

    filep = mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (!filep) {
        perror("mmap");
        return -1;
    }

    hpgl_parse(filep, len);
    munmap(filep, len);

    return 0;
}

int read_int(int16_t *intp) {
    char buf[8];
    char *bufp;
    int found;

    found = 0;

    bufp  = buf;

    memset(&buf, 0, 8);

    while (NOT_EOF()) {
        if (isdigit(*hpglp)) {
            *bufp = *hpglp;
            bufp++;
            found = 1;
        } else {
            *intp = atoi(buf);
            if (found)
                return STATE_FOUND;
            else
                return STATE_NOT_FOUND;
        }
        hpglp++;
    }
    return STATE_EOF;
}

int read_point(point *pntp) {
    char *prevp;

    prevp = hpglp;

    if (IS_END(*hpglp))
        return STATE_END;
    if (!NOT_EOF())
        return STATE_EOF;

    while (IS_SEP(*hpglp) && NOT_EOF())
        hpglp++;

    if (isdigit(*hpglp))
        if (read_int(&(pntp->x)) == STATE_NOT_FOUND)
            goto not_found;

    while (IS_SEP(*hpglp) && NOT_EOF())
        hpglp++;

    if (isdigit(*hpglp))
        if (read_int(&(pntp->y)) == STATE_NOT_FOUND)
            goto not_found;

    return STATE_FOUND;
not_found:
    hpglp = prevp;
    return STATE_NOT_FOUND;
}

int read_insn(command **cmdp) {
    char insn[3];
    char *insnp;
    int found = 0;
    int i     = 0;

    insnp     = insn;

    memset(&insn, 0, 3);

    while (NOT_EOF()) {
        if (isupper(*hpglp) && isupper(*(hpglp + 1))) {
            insn[0] = *hpglp;
            insn[1] = *(hpglp + 1);
            hpglp += 2;
            found = 1;
            break;
        }
        hpglp++;
    }

    if (!found)
        return STATE_EOF;

    found = 0;

    while (commands[i].mnemonic) {
        if (commands[i].mnemonic[0] == insn[0]
            && commands[i].mnemonic[1] == insn[1]) {
            *cmdp = &(commands[i]);
            found = 1;
            break;
        }
        i++;
    }

    if (!found) {
        eprintf("unknown mnemonic %s\n", insn);
        return STATE_UNKN;
    }

    return 0;
}

void not_implemented(command *cmd) {
    eprintf("%s:\tnot implemented\n", cmd->mnemonic);
    return;
}

void cmd_initialize(command *cmd) {
    debugprintf("%s:\tinitialized\n", cmd->mnemonic);
    return;
}

void cmd_defaults(command *cmd) {
    debugprintf("%s:\tdefaults loaded\n", cmd->mnemonic);
    return;
}

void cmd_pen_down(command *cmd) {
    char *prevp;
    path *tpath;
    int cnt = 0;

    debugprintf("%s:\t", cmd->mnemonic);

    tpath              = malloc(sizeof(path));
    tpath->npoints     = 1;
    tpath->path_pen    = current_pen;

    tpath->points[0].x = curp.x;
    tpath->points[0].y = curp.y;

    while (read_point(&cmd->p) == STATE_FOUND) {
        debugprintf("(%d, %d) ", cmd->p.x, cmd->p.y);
        cnt++;

        tpath->points[tpath->npoints].x = cmd->p.x;
        tpath->points[tpath->npoints].y = cmd->p.y;

        tpath->npoints++;

        if (pd1.x == -1) {
            pd1.x = cmd->p.x;
            pd1.y = cmd->p.y;
            pd2.x = cmd->p.x;
            pd2.y = cmd->p.y;
        }

        if (cmd->p.x < pd1.x)
            pd1.x = cmd->p.x;
        if (cmd->p.y < pd1.y)
            pd1.y = cmd->p.y;
        if (cmd->p.x > pd2.x)
            pd2.x = cmd->p.x;
        if (cmd->p.y > pd2.y)
            pd2.y = cmd->p.y;

        if (cnt % 6 == 0)
            debugprintf("\n\t");
    }

    paths[npaths] = tpath;
    npaths++;

    curp.x = cmd->p.x;
    curp.y = cmd->p.y;

    debugprintf("\n\tadded path %d\n", npaths);
}

void cmd_pen_up(command *cmd) {
    char *prevp;
    int cnt = 0;
    debugprintf("%s:\t", cmd->mnemonic);
    while (read_point(&cmd->p) == STATE_FOUND) {
        debugprintf("(%d, %d) ", cmd->p.x, cmd->p.y);
        cnt++;
        if (cnt && !(cnt % 6))
            debugprintf("\n\t");
    }
    curp.x = cmd->p.x;
    curp.y = cmd->p.y;
    debugprintf("\n");
}

void cmd_label(command *cmd) {
    label *tlabel;
    char *p;
    int len;

    tlabel = malloc(sizeof(label));

    p      = hpglp;
    while (*p != HPGL_ETX)
        p++;
    len = p - hpglp;

    p   = (char *) malloc(len + 1);
    memcpy(p, hpglp, len);
    *(p + len) = 0;

    debugprintf("%s:\t\"%s\"\n", cmd->mnemonic, p);

    tlabel->p.x  = curp.x;
    tlabel->p.y  = curp.y;
    tlabel->text = p;

    hpglp += len;

    labels[nlabels] = tlabel;
    nlabels++;
}

void cmd_input_p1_p2(command *cmd) {
    eprintf("%s:\t", cmd->mnemonic);

    if (read_point(&p1) == STATE_FOUND) {
        eprintf("p1: %d, %d\t", p1.x, p1.y);
    } else {
        eprintf("p1: corrupted!\t");
    }

    hpglp++;

    if (read_point(&p2) == STATE_FOUND) {
        eprintf("p2: %d, %d\t", p2.x, p2.y);
    } else {
        eprintf("p2: corrupted!\t");
    }
    eprintf("\n");
}

void cmd_input_window(command *cmd) {
    eprintf("%s:\t", cmd->mnemonic);

    if (read_point(&w1) == STATE_FOUND) {
        eprintf("w1: %d, %d\t", w1.x, w1.y);
    } else {
        eprintf("w1: corrupted!\t");
    }

    hpglp++;

    if (read_point(&w2) == STATE_FOUND) {
        eprintf("w2: %d, %d\t", w2.x, w2.y);
    } else {
        eprintf("w2: corrupted!\t");
    }
    eprintf("\n");
}

void cmd_scale(command *cmd) {
    eprintf("%s:\t", cmd->mnemonic);

    if (read_int(&xmin) != STATE_FOUND)
        eprintf("xmin: corrupted!\t");

    hpglp++;

    if (read_int(&xmax) != STATE_FOUND)
        eprintf("xmax: corrupted!\t");

    hpglp++;

    eprintf("x: %d-%d, ", xmin, xmax);

    if (read_int(&ymin) != STATE_FOUND)
        eprintf("ymin: corrupted!\t");

    hpglp++;

    if (read_int(&ymax) != STATE_FOUND)
        eprintf("ymax: corrupted!\t");

    eprintf("y: %d-%d\t", ymin, ymax);

    eprintf("\n");
}

void cmd_rotate(command *cmd) {
    int16_t degs;

    eprintf("%s:\t", cmd->mnemonic);

    if (read_int(&degs) == STATE_FOUND)
        eprintf("degs: %d\t", degs);
    else
        eprintf("degs: corrupted!\t");

    eprintf("(won't rotate)\n");
}

void cmd_select_pen(command *cmd) {
    int16_t t;

    debugprintf("%s:\t", cmd->mnemonic);

    if (read_int(&t) == STATE_FOUND) {
        debugprintf("pen: %d\t", t);
        current_pen = &pens[t % 8];
    } else {
        debugprintf("pen: corrupted!\t");
    }
    debugprintf("selected: %d (%s)\n", (int) (current_pen - pens),
                current_pen->name);
}
