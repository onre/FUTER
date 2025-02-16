#pragma once

#include <stdint.h>
#include <ctype.h>

#define INITIAL_PATH 256

#define HPGL_ETX '\003' /* end of text */
#define HPGL_TERMINATOR ';'
#define HPGL_SEPARATOR ','

#define STATE_INSN (1 << 0)
#define STATE_FOUND (1 << 1)
#define STATE_NOT_FOUND (1 << 2)

#define STATE_LABEL (1 << 3)
#define STATE_TERM (1 << 4)
#define STATE_SEP (1 << 5)
#define STATE_SEP_OR_TERM (1 << 6)
#define STATE_EOF (1 << 7)
#define STATE_UNKN (1 << 8)
#define STATE_END (1 << 9)

#define IS_END(c) (c == HPGL_ETX || c == HPGL_TERMINATOR)
#define IS_SEP(c) (c == HPGL_SEPARATOR || isspace(c))
#define NOT_EOF() (hpglp < hpglendp - 1)

typedef struct point {
    int16_t x;
    int16_t y;
} point;

typedef struct label {
    point p;
    char *text;
} label;

typedef struct command {
  char *mnemonic;
  void (*handler)(struct command *);
  union {
    point p;
    int n;
    char *label;
  };
} command;

typedef struct pen {
    int index;
    char *name;
    uint32_t argb;
} pen;

typedef struct path {
    pen *path_pen;
    int npoints;
    int maxpoints;
    point points[512];
} path;

void hpgl_init(void);

int hpgl_read_file(char *);
void hpgl_parse(char *, int);
typedef struct scaler_state scaler_state;
void hpgl_set_scaler(scaler_state *);

void not_implemented(command *);

void cmd_character_slant(command*);
void cmd_defaults(command *);
void cmd_initialize(command *);
void cmd_input_p1_p2(command *);
void cmd_input_window(command *);
void cmd_label(command *);
void cmd_pen_down(command *);
void cmd_pen_up(command *);
void cmd_rotate(command *);
void cmd_scale(command *);
void cmd_select_pen(command *);

int read_insn(command **);
int read_point(point *);
int read_float(float *);
int read_int(int16_t *);
int read_str(char *);

void init_canvas(int, int);

extern path **paths;
extern int npaths;
extern pen pens[];

extern label **labels;
extern int nlabels;
