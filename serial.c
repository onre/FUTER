#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>

#include "flucky-luke.h"
#include "serial.h"

int serfd;

char *serpath;

sercmd *sercmdp;
char *recvp, *inbuf, *inbufp, *printbuf;

int printbuflen;

struct termios *sertp;

struct sigaction saalrm;
struct itimerval it;

devinfo scopeinfo;

static int initialized;

scopeoption scopeoptions[] = {
    {.acronym = "IEEE", .description = "IEEE-488/GP-IB interface"},
    {.acronym = "MP", .description = "Math+"},
    {.acronym = "EM", .description = "Extended Memory"},
    {.acronym = "EXT", .description = "External Trigger"},
    {0},
};

char *cmds[] = {
    "AS",  /* autoset */
    "AT",  /* arm trigger */
    "CL",  /* calibrate */
    "DS",  /* default setup */
    "GL",  /* go to local */
    "GR",  /* go to remote */
    "ID",  /* identification */
    "LL",  /* local lockout */
    "PC",  /* program communication */
    "PS",  /* program setup */
    "PT",  /* program text */
    "PW",  /* program waveform */
    "QM",  /* query measurement */
    "QP1", /* query print */
    "QS",  /* query setup */
    "QT",  /* query text */
    "QW",  /* query waveform */
    "RI",  /* reset instrument */
    "RS",  /* recall setup */
    "SS",  /* save setup */
    "ST",  /* status */
    "TA"   /* trigger acquisition */
};

void ser_init(void) {
    serfd = -1;

    malloc_and_check(sercmdp, sizeof(sercmd));
    malloc_and_check(inbuf, SER_INPUT_BUFFER);
    malloc_and_check(printbuf, SER_PRINT_BUFFER);
    malloc_and_check(serpath, 16);
    malloc_and_check(sertp, sizeof(struct termios));

    memset(sertp, 0, sizeof(struct termios));
    memset(printbuf, 0, SER_PRINT_BUFFER);

    while (serfd < 1) {
        for (int i = 0; i < 10; i++) {
            sprintf(serpath, "/dev/ttyUSB%d", i);
            errno = 0;
            serfd = open(serpath, O_RDWR);
            if (errno)
                continue;
            else
                break;
        }
        if (serfd < 1) {
            eprintf("no ports found, sleeping for a bit...\n");
            sleep(5);
        } else {
            eprintf("connected to %s\n", serpath);
            break;
        }
    }

    if (tcgetattr(serfd, sertp)) {
        perror("tcgetattr");
        exit(-1);
    }

    if (cfsetspeed(sertp, B38400)) {
        perror("cfsetspeed");
        exit(-1);
    }
    cfmakeraw(sertp);
    if (tcsetattr(serfd, TCSANOW, sertp)) {
        perror("tcsetattr");
        exit(-1);
    }

    return;
}

void ser_putc(int c) {
    int t;
    t = c;
    write(serfd, &t, 1);
}

int ser_read(void *buf, int len) {
    int nread;

    errno = 0;

    nread = read(serfd, buf, len);

    if (errno && errno != EINTR) {
        perror("ser_read: read()");
        exit(-1);
    }

    return nread;
}

int ser_getc(void) {
    int c = 0;

again:
    errno = 0;

    read(serfd, &c, 1);

    if (errno && errno != EINTR) {
        perror("ser_getc: read()");
        return -1;
    } else {
        return c;
    }
}

int scope_init(void) {
    int tries, len, n;
    char *p;

    tries = 0;

    if (send_cmd(CPL_CMD_IDENTIFICATION)) {
        eprintf("scope_init: did not get OK ACK, let's try "
                "reading... ");
        do {
            set_timeout(5, 0);

            while (1) {
                (void) ser_getc();
                if (errno)
                    break;
            }
            if (!send_cmd(CPL_CMD_IDENTIFICATION))
                break;
            tries++;
            eprintf("and again... ");
        } while (tries < 5);

        eprintf("nope, won't talk to us\n");
        if (tries == 5)
            return -1;
    }

    set_timeout(2, 0);

    recvp = inbuf;

    while (1) {
        *recvp = ser_getc();
        if (errno == EINTR) {
            *recvp = 0;
            break;
        }
        recvp++;
    }

    if (scope_parse_identification(inbuf))
        return -1;

    return 0;
}

void scope_print_identification(void) {
    if (!initialized) {
        eprintf("Can't print before initialization is done.\n");
        return;
    }

    eprintf("\n %s %s\n\n", scopeinfo.make, scopeinfo.model);
    eprintf(" Scope firmware:            %s\n", scopeinfo.swvers);
    eprintf(" MCU firmware:              %s\n", scopeinfo.uhmvers);
    eprintf(" Front panel firmware:      %s\n", scopeinfo.ufovers);
    eprintf("\n");
    eprintf(" Installed options:         ");

    for (int i = 0; i < SCOPE_MAX_OPTIONS; i++) {
        if (!scopeinfo.options[i])
            break;
        eprintf("%s", scopeinfo.options[i]->description);
        if (scopeinfo.options[i + 1])
            eprintf(", ");
    }
    eprintf("\n");
}

int scope_parse_identification(char *id) {
    char *p;
    int n;

    p = strtok(id, ";");
    if (!p)
        goto idfail;
    scopeinfo.make = strdup(p);
    p              = strtok(NULL, ";");
    if (!p)
        goto idfail;
    scopeinfo.model = strdup(p);
    strtok(NULL, ";");
    p = strtok(NULL, ";");
    if (!p)
        goto idfail;
    scopeinfo.swvers = strdup(p);
    p                = strtok(NULL, ";");
    if (!p)
        goto idfail;
    scopeinfo.uhmvers = strdup(p);
    p                 = strtok(NULL, ";");
    if (!p)
        goto idfail;
    scopeinfo.ufovers = strdup(p);

    scopeinfo.options = malloc(SCOPE_MAX_OPTIONS * sizeof(char *));
    memset(scopeinfo.options, 0, SCOPE_MAX_OPTIONS);

    n = 0;

    while ((p = strtok(NULL, ";"))) {
        for (int i = 0; i < SCOPE_MAX_OPTIONS; i++) {
            if (strncmp(scopeoptions[i].acronym, p,
                        strlen(scopeoptions[i].acronym)))
                continue;
            scopeinfo.options[n] = &scopeoptions[i];
            break;
        }

        n++;

        if (n == SCOPE_MAX_OPTIONS) {
            eprintf("more than %d options?\n", SCOPE_MAX_OPTIONS);
            break;
        }
    }

    initialized = 1;

    return 0;
idfail:
    eprintf("corrupt id string? got %s\n", id);
    return 1;
}

int send_cmd(int cmdi) {
    int ack, c, ret;

    ret = 0;

    dprintf("RS-232: send: %s\n", cmds[cmdi]);

    write(serfd, cmds[cmdi], strlen(cmds[cmdi]));
    c = CPL_END;
    write(serfd, &c, 1);

    ack = ser_getc();

    if (ser_getc() != CPL_END)
        wprintf("ack not followed by CPL_END\n");

    dprintf("RS-232: recv: ");

    switch (ack) {
    case CPL_ACK_OK:
        dprintf("OK\n");
        return 0;
    case CPL_ACK_SYNTAX_ERROR:
        dprintf("syntax error\n");
        return 1;
    case CPL_ACK_EXEC_ERROR:
        dprintf("execution error\n");
        return 2;
    case CPL_ACK_COMM_ERROR:
        dprintf("comm error\n");
        return 3;
    default:
        dprintf("unknown ack %d\n", ack);
        return 4;
    }
}

void print_response(void) {
    char *cbuf;
    int c, t, done;

    cbuf = malloc(9);
    memset(cbuf, 0, 9);

    done = t = c = 0;

    eprintf("  ");
    while (1) {
        c = ser_getc();

        if (isprint(c)) {
            eprintf("%02x (%c) ", c, c);
            cbuf[t] = c;
        } else if (c == CPL_END || c == 0) {
            eprintf("%02x END", c);
            cbuf[t] = ' ';
            done    = 1;
        } else {
            eprintf("%02x ?   ", c);
            cbuf[t] = ' ';
        }

        if (t == 7) {
            t = 0;
            eprintf("\t%s", cbuf);
            if (!done)
                eprintf("\n  ");
            memset(cbuf, 0, 9);
        } else
            t++;

        if (done) {
            eprintf("\n");
            break;
        }
    }
}

void null_handler(int signum) { return; }

void set_timeout(int sec, int usec) {
    memset(&saalrm, 0, sizeof saalrm);
    memset(&it, 0, sizeof it);

    saalrm.sa_handler = null_handler;
    saalrm.sa_flags   = SA_RESETHAND;

    if (sigaction(SIGALRM, &saalrm, NULL) == -1) {
        perror("sigaction");
        exit(-1);
    }

    it.it_value.tv_usec = usec;
    it.it_value.tv_sec  = sec;

    setitimer(ITIMER_REAL, &it, 0);
}

void read_to_print_buffer(void) {
    int nread, c;
    int tfd;

    nread = printbuflen = 0;

    recvp               = printbuf;

    while (1) {
        static int n, start;

        set_timeout(1, 0);

        nread = ser_read(recvp, 64);

        if (errno == EINTR) /* alarm worked */
            break;
        else if (errno) {
            perror("ser_read()");
            exit(-1);
        }

        recvp += nread;
        printbuflen += nread;

        if (!start)
            start = time(NULL);

        if (!n) {
            n = time(NULL);
            eprintf("\r%d bytes received", printbuflen);
        } else if (time(NULL) != n) {
            n = time(NULL);
            eprintf("\r%d bytes received (%d bytes / second)",
                    printbuflen, printbuflen / (n - start));
        }
    }
    eprintf(" - transfer complete\n");
}

int save_print_buffer(char *path) {
    int fd, nwritten;

    fd = open(path, O_WRONLY | O_CREAT, 0644);

    if (!fd) {
        perror("open");
        return -1;
    }

    nwritten = write(fd, printbuf, printbuflen);

    if (nwritten != printbuflen) {
        perror("write");
        return -1;
    }

    close(fd);

    eprintf("print buffer written to %s\n", path);

    return 0;
}
