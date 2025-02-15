#pragma once

#include "os.h"
#include "utype.h"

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

uhast *uhast_init(void);
unteger uhast_got(uhast *uhastp, char *keyp);
uhastent *uhast_get(uhast *uhastp, char *keyp);
unteger uhast_set(uhast *uhastp, char *keyp, void *data, size_t len);
void uhast_stroy(uhast *uhastp);
void uhast_clear_entry(uhastent *uhastentp);
uhastkey uhast_hash(char *keyp);
void uhast_rekey(uhast *uhastp);
unteger uhast_key_to_index(uhast *uhastp, uhastkey key);
char **uhast_keys(uhast *uhastp);
