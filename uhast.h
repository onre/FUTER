#pragma once

#include "u_os.h"
#include "utype.h"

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
