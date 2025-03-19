#include "futer.h"
#include "fucros.h"
#include "os.h"

#define FUTER_STRING_INITIAL_N 8
#define IS_WHITESPACE(n)                              \
    (n == ' ' || n == '\r' || n == '\t' || n == '\n')

void futer_string_destroy(futer_string_t *fsp) {
    FUCHECK(fsp, FUTYPE_STRING);

    if (fsp->bytes) free(fsp->bytes);
    free(fsp);
}

void futer_string_analyze(futer_string_t *fsp) {
    FUCHECK(fsp, FUTYPE_STRING);

    if (!fsp->awhitespace) {
        calloc_and_check(
            fsp->whitespace, FUTER_STRING_INITIAL_N, sizeof(char *)
        );
        fsp->awhitespace = FUTER_STRING_INITIAL_N;
    }

    if (!fsp->anewlines) {
        calloc_and_check(
            fsp->newlines, FUTER_STRING_INITIAL_N, sizeof(char *)
        );
        fsp->anewlines = FUTER_STRING_INITIAL_N;
    }

    for (int i = 0; i < fsp->len; i++) {
        switch (fsp->bytes[i]) {
        case '\n':
            if (fsp->nnewlines == fsp->anewlines)
                reallocarray_and_check(
                    fsp->newlines, (fsp->anewlines *= 2), sizeof(char *)
                );
            fsp->newlines[fsp->nnewlines] = &fsp->bytes[i];
            fsp->nnewlines++;
            break;
        case '\t':
        case ' ':
        case '\r':
            if (fsp->nwhitespace == fsp->awhitespace)
                reallocarray_and_check(
                    fsp->whitespace,
                    (fsp->awhitespace *= 2),
                    sizeof(char *)
                );
            fsp->whitespace[fsp->nwhitespace] = &fsp->bytes[i];
            fsp->nwhitespace++;
            break;
        default:
            break;
        };
    }
}

futer_string_t *futer_string_new(char *str) {
    futer_string_t *ret;
    int len;

    calloc_and_check(ret, 1, sizeof(futer_string_t));

    OF_FUTYPE(ret, FUTYPE_STRING);

    len = -1;

    if (str == NULL) {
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

futer_string_t *
futer_string_substring_p(futer_string_t *fsp, char *start, char *end) {
    futer_string_t *ret;
    char *buf;
    size_t buflen;

    FUCHECK(fsp, FUTYPE_STRING);

    if (start - fsp->bytes > fsp->len - 1) {
        debugprintf(D_WTF
                    "start pointer is pointing outside the string\n");
        return NULL;
    }

    if (end && end - fsp->bytes > fsp->len - 1) {
        debugprintf(D_WTF "end pointer is pointing outside the string\n"
        );
        return NULL;
    }

    if (end) buflen = end - start;
    else buflen = end - fsp->bytes;

    calloc_and_check(buf, buflen + 1, sizeof(char));
    memcpy(buf, start, buflen);
    ret = futer_string_new(buf);
    free(buf);

    return ret;
}

futer_string_t *futer_string_substring(
    futer_string_t *fsp, uint16_t start, uint16_t n
) {
    futer_string_t *ret;
    char *buf;
    size_t buflen;

    FUCHECK(fsp, FUTYPE_STRING);

    if (start + n >= fsp->len) {
        debugprintf(D_WTF "requested substring out of bounds\n");
        return NULL;
    }

    if (n) buflen = n;
    else buflen = fsp->len - start;

    calloc_and_check(buf, buflen + 1, sizeof(char));
    memcpy(buf, fsp->bytes + start, buflen);
    ret = futer_string_new(buf);
    free(buf);

    return ret;
}

futer_string_t *futer_string_copy(futer_string_t *fsp) {
    futer_string_t *ret;
    FUCHECK(fsp, FUTYPE_STRING);

    calloc_and_check(ret, 1, sizeof(futer_string_t));

    OF_FUTYPE(ret, FUTYPE_STRING);

    ret->len = fsp->len;

    if (!ret->len) NOPE("fustring len == 0 which never happens");
    else if (ret->len == 1) calloc_and_check(ret->bytes, 1, 1);
    else {
        calloc_and_check(ret->bytes, 1, ret->len);
        memcpy(ret->bytes, fsp->bytes, ret->len);
    }

    return ret;
}

futer_string_t *futer_string_new_asprintf(const char *fmt, ...) {
    futer_string_t *ret;
    va_list va;
    char **buf;

    calloc_and_check(ret, 1, sizeof(futer_string_t));

    OF_FUTYPE(ret, FUTYPE_STRING);

    buf = &ret->bytes;

    va_start(va, fmt);
    ret->len = vasprintf(buf, fmt, va);
    va_end(va);
    ret->len++;

    return ret;
}
