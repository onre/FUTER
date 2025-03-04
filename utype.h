#pragma once

#include "u_os.h"

typedef long unteger;

typedef struct ubject *(*numethp)(struct ubject *me);

/* ubjtype specific data structures */

typedef struct ubjstate {
    char *name;
    char *desc;
} ubjstate;

typedef struct ubjio {
    char *path;
    int fd;
    char *buf;
} ubjio;

typedef struct ubjserio {
    char *path;
    int fd;
    char *buf;
    int speed;
} ubjserio;

typedef struct ubjwin {
    uint16_t width;
    uint16_t height;
} ubjwin;

typedef struct ubjpoint {
    uint16_t x;
    uint16_t y;
} ubjpoint;

typedef struct ubjstring {
    char *bytes;
    size_t len;
} ubjstring;

typedef struct uhast uhast;

typedef struct ubject {
    struct ubjtype *type;

    unteger n;    /* n'th instance of this ubjtype */
    unteger refs; /* refcount */
    char *strp;   /* quick access to string interpretation */

    size_t len;   /* instance data length */
    union {       /* instance data */
        unteger* integer;
        ubjstring *stringp;
        struct uframe *uframep;
        struct utterance *utterancep;
        ubjstate *statep;
        ubjio *iop;
        ubjserio *seriop;
        ubjwin *winp;
        ubjpoint *pointp;
        void *avoid;
    };
    struct ubject *(*meths[26])(struct ubject *me); /* old meths */
    uhast *numeths; /* nu meth hash table */

    void (*nu)(struct ubject *me, void *avoid);

    char *(*str)(
        struct ubject *me); /* string representation for coercion */
    char *_str;             /* cache */
    char *(*pretty)(
        struct ubject *me); /* string representation for printing */
    char *_pretty;          /* another cache */
    char *_prettyfmt; /* for figuring out whether pretty is still pretty */
    unteger (*val)(struct ubject *me);
    unteger (*getlen)(struct ubject *me);
    void (*setlen)(struct ubject *me,
                   unteger len); /* call before assigning */
    void (*stroy)(struct ubject *me);
    struct ubject *(*copy)(struct ubject *me);
    struct ubject *(*call)(struct ubject *me,
                           char name); /* old meths */
    /* add a nu-meth */
    struct ubject *(*addmeth)(struct ubject *me, char *name,
                              numethp meth);
    /* call a nu-meth */
    struct ubject *(*callmeth)(struct ubject *me, char *name);
} ubject;

typedef struct utterance {
    char *verb;
    char *desc;
    int nargs;
    ubject *(*doit)(void);
} utterance;

typedef struct uframe {
    ubject **uarg;
    utterance *curcmd;
    ubject **stak, **stakp;
    unteger n;
} uframe;

typedef struct uknown {
    ubject *ubj;
    char *name;
    int refcnt;
} uknown;

typedef struct ubjectm {
    char *name;
    char *desc;

    ubject *(*doit)(ubject *);
} ubjectm;

typedef struct ubjtype {
    char *name;
    char *desc;
    char *fmt;
    char *_binfmt;
    char *_hexfmt;
    char *_decfmt;
    ubjectm **meths;
    ubject *urbject;
    unteger n;
    ubject **children;
} ubjtype;

/**
 * TODO: use this.
 */
typedef struct usymtab {
    struct symtabent **ents;   /* just keep on adding to end */
    struct symtabent **alphab; /* lowercase alphabetically sorted */
    struct symtabent *lastent; /* for quick addition */
    unteger nents;             /* how many do we have? */
} usymtab;

typedef struct symtabent {
    char *name;
    ubject *up;
} symtabent;

/**
 * lol uhast
 */
  
typedef uint64_t uhastkey;

#define UHASTKEY_MAX UINT64_MAX
#define UHASTKEY_MIN 0

typedef struct uhastent {
    uhastkey key;
    char *keystr;
    size_t len;
    void *data;
    struct uhastent *next;
    struct uhastent *prev;
} uhastent;

typedef struct uhast {
    uhastent **data;
    uhastent *first;
    uhastent *last;
    unteger alloc;
    unteger len;
    uhastkey minkey;
    uhastkey maxkey;
    int state;
} uhast;

#define UHAST_STATE_DIRTY 1

#define UHAST_INIT_ALLOC 1024

#define UHAST_OK         0
#define UHAST_NOT_FOUND  1
#define UHAST_BAD_KEY    2
#define UHAST_TABLE_FULL 3
#define UHAST_EXISTS     4

/**
 * ...instead of that one, we got ourselves a hash table implementation!
 */

extern ubjtype **ubjtypes;
extern int nubjtypes;

extern uhast *lessergod;
