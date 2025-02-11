#pragma once

#include "os.h"
#include "utype.h"

typedef uint64_t uhastkey;

typedef struct uhastent {
    uhastkey key;
    size_t len;
    void *data;
} uhastent;

typedef struct uhast {
    uhastent **data;
    unteger alloc;
    unteger len;
} uhast;

#define UHAST_INIT_ALLOC 1024

#define UHAST_OK         0
#define UHAST_NOT_FOUND  1
#define UHAST_BAD_KEY    2
#define UHAST_TABLE_FULL 3

uhast *uhast_init(void);
unteger uhast_got(uhast *uhastp, char *keyp);
uhastent *uhast_get(uhast *uhastp, char *keyp);
unteger uhast_set(uhast *uhastp, char *keyp, void *data, size_t len);
void uhast_stroy(uhast *uhastp);
void uhast_clear_entry(uhastent *uhastentp);
uhastent **uhast_dump(uhast *uhastp);
uhastkey uhast_hash(char *keyp);
