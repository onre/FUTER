#include "futer.h"
#include "fucros.h"
#include "string.h"

#include "os.h"

void futer_string_destroy(futer_string_t *stringp) {
    FUCHECK(stringp, FUTYPE_STRING);

    if (stringp->bytes) free(stringp->bytes);
    free(stringp);
}

void futer_string_analyze(futer_string_t *stringp) {
    int word_seen;
    FUCHECK(stringp, FUTYPE_STRING);

    word_seen = 0;

    if (!stringp->analysis)
        calloc_and_check(
            stringp->analysis, 1, sizeof(futer_string_analysis_t)
        );

    if (!stringp->analysis->whitespace) {
        calloc_and_check(
            stringp->analysis->whitespace,
            FUTER_STRING_INITIAL_N,
            sizeof(char *)
        );
        stringp->analysis->awhitespace = FUTER_STRING_INITIAL_N;
    }

    if (!stringp->analysis->newlines) {
        calloc_and_check(
            stringp->analysis->newlines,
            FUTER_STRING_INITIAL_N,
            sizeof(char *)
        );
        stringp->analysis->anewlines = FUTER_STRING_INITIAL_N;
    }

    if (!stringp->analysis->words) {
        calloc_and_check(
            stringp->analysis->words,
            FUTER_STRING_INITIAL_N,
            sizeof(char *)
        );
        stringp->analysis->awords = FUTER_STRING_INITIAL_N;
    }

    for (int i = 0; i < stringp->len; i++) {
        switch (stringp->bytes[i]) {
        case '\n':
            if (stringp->analysis->nnewlines
                == stringp->analysis->anewlines)
                reallocarray_and_check(
                    stringp->analysis->newlines,
                    (stringp->analysis->anewlines *= 2),
                    sizeof(char *)
                );
            stringp->analysis->newlines[stringp->analysis->nnewlines] =
                &stringp->bytes[i];
            stringp->analysis->nnewlines++;
            word_seen = 0;
            break;
        case '\t':
        case ' ':
        case '\r':
            if (stringp->analysis->nwhitespace
                == stringp->analysis->awhitespace)
                reallocarray_and_check(
                    stringp->analysis->whitespace,
                    (stringp->analysis->awhitespace *= 2),
                    sizeof(char *)
                );
            stringp->analysis
                ->whitespace[stringp->analysis->nwhitespace] =
                &stringp->bytes[i];
            stringp->analysis->nwhitespace++;
            word_seen = 0;
            break;
        default:
            if (word_seen == 0) {
                word_seen = 1;
                if (stringp->analysis->nwords
                    == stringp->analysis->awords)
                    reallocarray_and_check(
                        stringp->analysis->words,
                        (stringp->analysis->awords *= 2),
                        sizeof(char *)
                    );
                stringp->analysis->words[stringp->analysis->nwords] =
                    &stringp->bytes[i];
                stringp->analysis->nwords++;
            }
            break;
        };
    }
}

#define _CHECK_WHERE_WHEREP                                 \
    FUCHECK(stringp, FUTYPE_STRING);                        \
    if (wherep) where = wherep - stringp->bytes;            \
    if (where < 0 || where > stringp->len - 1) {            \
        debugprintf(D_WTF "where is outside the string\n"); \
        return -1;                                          \
    }                                                       \
    if (!stringp->analysis) futer_string_analyze(stringp);

/* find previous word in string. wherep overrides where if non-null
 * @returns futer_string_index_t index to the previous word's first character
 */
futer_string_index_t futer_string_prev_word(
    futer_string_t *stringp, futer_string_index_t where, char *wherep
) {
    _CHECK_WHERE_WHEREP;

    if (stringp->analysis->nwords < 2) return 0;

    for (int i = 1; i < stringp->analysis->nwords - 1; i++)
        if (where > stringp->analysis->words[i] - stringp->bytes
            && where < stringp->analysis->words[i + 1] - stringp->bytes)
            return stringp->analysis->words[i - 1] - stringp->bytes;
    return -1;
}

/* find previous word boundary in string
 * @returns futer_string_index_t index to the previous word boundary character
 */
futer_string_index_t futer_string_prev_word_boundary(
    futer_string_t *stringp, futer_string_index_t where, char *wherep
) {
    _CHECK_WHERE_WHEREP;

    if (stringp->analysis->nwords < 2) return 0;

    for (int i = 1; i < stringp->analysis->nwords - 1; i++)
        if (where > stringp->analysis->words[i] - stringp->bytes
            && where < stringp->analysis->words[i + 1] - stringp->bytes)
            return (stringp->analysis->words[i] - stringp->bytes)
                       ? (stringp->analysis->words[i] - stringp->bytes)
                             - 1
                       : 0;
    return -1;
}

/* find next word in string
 * @returns futer_string_index_t index to the next word's first character
 */
futer_string_index_t futer_string_next_word(
    futer_string_t *stringp, futer_string_index_t where, char *wherep
) {
    _CHECK_WHERE_WHEREP;

    if (stringp->analysis->nwords < 2) return 0;

    for (int i = 1; i < stringp->analysis->nwords - 2; i++)
        if (where > stringp->analysis->words[i] - stringp->bytes
            && where < stringp->analysis->words[i + 1] - stringp->bytes)
            return stringp->analysis->words[i + 1] - stringp->bytes;
    return -1;
}

/* find the current word's beginning position in string
 * @returns futer_string_index_t index to the first letter of the current word
 */
futer_string_index_t futer_string_current_word_beginning(
    futer_string_t *stringp, futer_string_index_t where, char *wherep
) {
    futer_string_index_t tindex;
    _CHECK_WHERE_WHEREP;

    for (int i = 0; i < stringp->analysis->nwords - 1; i++)
        if (where > stringp->analysis->words[i] - stringp->bytes
            && where < stringp->analysis->words[i + 1] - stringp->bytes)
            tindex = stringp->analysis->words[i] - stringp->bytes;

    for (; tindex > 0; tindex--)
        if (FUTER_IS_WHITESPACE(stringp->bytes[tindex - 1]))
            return tindex;

    return 0;
}

/* find next word boundary in string
 * @returns futer_string_index_t index to the next word's first character
 */
futer_string_index_t futer_string_next_word_boundary(
    futer_string_t *stringp, futer_string_index_t where, char *wherep
) {
    futer_string_index_t tindex;
    int whitespace_found = 0;
    _CHECK_WHERE_WHEREP;

    if (stringp->analysis->nwords < 2) return 0;

    for (int i = 1; i < stringp->analysis->nwords - 1; i++)
        if (where > stringp->analysis->words[i] - stringp->bytes
            && where < stringp->analysis->words[i + 1] - stringp->bytes)
            tindex = stringp->analysis->words[i] - stringp->bytes;

    for (; tindex < stringp->len - 1; tindex++)
        if (FUTER_IS_WHITESPACE(stringp->bytes[tindex])) {
            whitespace_found = 1;
            break;
        }
    if (whitespace_found) return tindex;
    else return -1;
}



futer_string_index_t futer_string_word(
    futer_string_t *stringp, futer_string_word_index_t wi
) {
    if (!stringp->analysis) futer_string_analyze(stringp);

    if (wi > stringp->analysis->nwords - 1) return -1;
    return stringp->analysis->words[wi] - stringp->bytes;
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

futer_string_t *futer_string_substring_p(
    futer_string_t *stringp, char *start, char *end
) {
    futer_string_t *ret;
    char *buf;
    size_t buflen;

    FUCHECK(stringp, FUTYPE_STRING);

    if (start - stringp->bytes > stringp->len - 1) {
        debugprintf(D_WTF
                    "start pointer is pointing outside the string\n");
        return NULL;
    }

    if (end && end - stringp->bytes > stringp->len - 1) {
        debugprintf(D_WTF "end pointer is pointing outside the string\n"
        );
        return NULL;
    }

    if (end) buflen = end - start;
    else buflen = end - stringp->bytes;

    calloc_and_check(buf, buflen + 1, sizeof(char));
    memcpy(buf, start, buflen);
    ret = futer_string_new(buf);
    free(buf);

    return ret;
}

futer_string_t *futer_string_substring(
    futer_string_t *stringp, futer_string_index_t start,
    futer_string_index_t n
) {
    futer_string_t *ret;
    char *buf;
    size_t buflen;

    FUCHECK(stringp, FUTYPE_STRING);

    if (start + n >= stringp->len) {
        debugprintf(D_WTF "requested substring out of bounds\n");
        return NULL;
    }

    if (n) buflen = n;
    else buflen = stringp->len - start;

    calloc_and_check(buf, buflen + 1, sizeof(char));
    memcpy(buf, stringp->bytes + start, buflen);
    ret = futer_string_new(buf);
    free(buf);

    return ret;
}

futer_string_t *futer_string_copy(futer_string_t *stringp) {
    futer_string_t *ret;
    FUCHECK(stringp, FUTYPE_STRING);

    calloc_and_check(ret, 1, sizeof(futer_string_t));

    OF_FUTYPE(ret, FUTYPE_STRING);

    ret->len = stringp->len;

    if (!ret->len) NOPE("fustring len == 0 which never happens");
    else if (ret->len == 1) calloc_and_check(ret->bytes, 1, 1);
    else {
        calloc_and_check(ret->bytes, 1, ret->len);
        memcpy(ret->bytes, stringp->bytes, ret->len);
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
