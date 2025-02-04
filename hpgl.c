#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>

#include "hpgl.h"

/* char 03 or 3b cuts */
/* char 2c separates params */

char *hpgl;
char *hpglp;
char *hpglendp;

point p1;
point p2;

command commands[] = {
    { .mnemonic = "IN", .handler = not_implemented },
    { .mnemonic = "DF", .handler = not_implemented },
    0
};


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

int hpgl_read_file(char *path) {
    int fd, state, err;
    struct stat* st;
    ssize_t len;
    char inst[3];
    char *instp;
    command *curcmdp;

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
    
    hpgl = mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    
    if (!hpgl) {
	perror("mmap");
	return -1;
    }

    memset(&inst, 0, 3);
    
    hpglp = hpgl;
    hpglendp = hpglp + len;

    instp = inst;

    state = STATE_INSN;

    #if 0
    while (hpglp < hpglendp) {
	switch (state) {
	case STATE_INSN:
	    if (instp < inst + 2) {
		*instp = *hpglp;
		instp++;
            } else if (instp == inst + 2) {
		instp = inst;
		state = what_next(instp);
            }
            break;
	    ;;
	case STATE_TERM:
	    
	default:
	    ;;
	}
	if (*hpglp == HPGL_TERMINATOR || *hpglp == HPGL_ETX) {
	    instp = inst;
	    fprintf(stderr, "processed %s\n", inst);
	    goto forward;
	} else if (instp < inst + 2) {
	    *instp = *hpglp;
	    instp++;
        } else {
	    ;
        }
    forward:
	hpglp++;
    }
    #endif

    while (1) {
	err = read_insn(&curcmdp);
	if (err) {
	    fprintf(stderr, "fail: %d\n", err);
	    break;
	} else {
	    fprintf(stderr, "insn %s\n", curcmdp->mnemonic);
	}
    }

    munmap(hpgl, len);

    return 0;
}

int read_insn(command **cmdp) {
    char insn[3];
    char *insnp;
    int found = 0;
    int i = 0;

    insnp = insn;

    memset(&insn, 0, 3);
    
    while (hpglp < hpglendp - 1) {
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
	if (commands[i].mnemonic[0] == insn[0] &&
	    commands[i].mnemonic[1] == insn[1]) {
	    *cmdp = &(commands[i]);
	    found = 1;
	    break;
	}
    }

    if (!found) {
	fprintf(stderr, "unknown mnemonic %s\n", insn);
	return STATE_UNKN;
    }

    return 0;
}

int what_next(char *insnp) {
    if (!strcmp(insnp, "IN"))
	return STATE_TERM;
    if (!strcmp(insnp, "PD"))
	return STATE_X;
    if (!strcmp(insnp, "PU"))
	return STATE_Y;

    
    return -1;
}

void not_implemented(command *cmd) {
    fprintf(stderr, "%s: not supported yet\n", cmd->mnemonic);
}
