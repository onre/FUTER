#pragma once

#define HPGL_ETX '\003' /* end of text */
#define HPGL_TERMINATOR ';'
#define HPGL_SEPARATOR ','

#define STATE_INSN (1 << 0)
#define STATE_X (1 << 1)
#define STATE_Y (1 << 2)
#define STATE_LABEL (1 << 3)
#define STATE_TERM (1 << 4)
#define STATE_SEP (1 << 5)
#define STATE_SEP_OR_TERM (1 << 6)
#define STATE_EOF (1 << 7)
#define STATE_UNKN (1 << 8)

#define IS_END(c) (c == HPGL_ETX || c == HPGL_TERMINATOR)
#define IS_SEP(c) (c == HPGL_SEPARATOR)

typedef struct point {
    int x;
    int y;
} point;

typedef struct command {
    char *mnemonic;
    void (*handler)(struct command *);
    union {
	point a;
	int n;
	char *label;
    };
} command;

int hpgl_read_file(char *);
int what_next(char *);
void not_implemented(command *);

int read_insn(command **);
int read_point(point *);
int read_float(float *);
int read_int(int *);
int read_str(char *);

