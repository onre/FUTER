#include "futer.h"
#include "../os.h"
#include "../x11.h"

void futer_string_stroy(futer_string *fsp) {
    FUCHECK(fsp, FUTYPE_STRING);

    if (fsp->bytes)
	free(fsp->bytes);
    free(fsp);
}

futer_string *futer_string_new(char *str) {
    futer_string *ret;
    int len;

    calloc_and_check(ret, 1, sizeof(futer_string));

    OF_FUTYPE(ret, FUTYPE_STRING);

    len = -1;

    if (str == NULL || *str == 0) {
        ret->len = 1;
        calloc_and_check(ret->bytes, 1, 1);
    } else {
        char *p;
        p = str;
        for (int i = 0; i < FUTER_STRING_MAX; i++) {
            if (!*p) {
                len = i + 1;
                break;
            }
            p++;
        }

        if (len == -1)
            NOPE("futer_string_new: *str longer than FUTER_STRING_MAX");

        ret->len = len;
        calloc_and_check(ret->bytes, 1, len);
        memcpy(ret->bytes, str, len - 1);
    }

    return ret;
}

futer_string *futer_string_copy(futer_string *fsp) {
    futer_string *ret;
    FUCHECK(fsp, FUTYPE_STRING);

    calloc_and_check(ret, 1, sizeof(futer_string));

    OF_FUTYPE(ret, FUTYPE_STRING);

    ret->len = fsp->len;

    if (!ret->len)
        NOPE("fustring len == 0 which never happens");
    else if (ret->len == 1)
        calloc_and_check(ret->bytes, 1, 1);
    else {
        calloc_and_check(ret->bytes, 1, ret->len);
        memcpy(ret->bytes, fsp->bytes, ret->len);
    }

    return ret;
}

