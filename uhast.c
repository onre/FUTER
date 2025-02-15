#include "flucky-luke.h"
#include "uhast.h"
#include "mem.h"

static unteger uherr;

uhast *uhast_init(void) {
    uhast *uhastp;

    uhastp         = calloc(1, sizeof(uhast));

    uhastp->data   = calloc(UHAST_INIT_ALLOC, sizeof(uhastent *));

    uhastp->alloc  = UHAST_INIT_ALLOC;
    uhastp->len    = 0;

    uhastp->minkey = UHASTKEY_MAX;
    uhastp->maxkey = UHASTKEY_MIN;

    uhastp->last   = NULL;
    uhastp->first  = NULL;

    uhastp->state  = 0;

    return uhastp;
}

/**
 * djb2 algorithm from http://www.cse.yorku.ca/~oz/hash.html
 */
uhastkey uhast_hash(char *keyp) {
    uhastkey hash = 5381;
    int c;

#ifdef HASHBUG
    eprintf("uhast_hash(): ");
#endif
    while ((c = *keyp++)) {
#ifdef HASHBUG
        eprintf("%02x ", c);
#endif
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }
#ifdef HASHBUG
    eprintf("\n");
#endif

    return hash;
}

uhastent *uhast_get(uhast *uhastp, char *keyp) {
    uhastkey key;
    unteger ret, index;

    if (!keyp || !strlen(keyp)) {
        uherr = UHAST_BAD_KEY;
        return NULL;
    }

    key   = uhast_hash(keyp);

    index = uhast_key_to_index(uhastp, key);
    if (index == -1) {
        uherr = UHAST_NOT_FOUND;
        return NULL;
    }

    if (uhastp->data[index])
        return uhastp->data[index];
    else
        NOPE("uhast_get(): index %ld empty\n", index);
}

uhastent *uhast_unset(uhast *uhastp, char *keyp) {
    unteger ret;
    uhastkey key;
    uhastent *entp;

    if (!keyp || !strlen(keyp)) {
        uherr = UHAST_BAD_KEY;
        return NULL;
    }

    entp = NULL;

    key  = uhast_hash(keyp);

    for (unteger n = 0; n < uhastp->len; n++)
        if (uhastp->data[n]->key == key) {
            uhastp->data[n]->key = 0;
            return uhastp->data[n];
        }

    uherr = UHAST_NOT_FOUND;
    return NULL;
}

void uhast_clear_entry(uhastent *uhastentp) {
    uhastentp->key = 0;
    uhastentp->len = 0;
    if (uhastentp->data)
        free(uhastentp->data);
}

unteger uhast_got(uhast *uhastp, char *keyp) {
    uhastkey key;

    if (!keyp || !strlen(keyp))
        return UHAST_BAD_KEY;

    key = uhast_hash(keyp);

    if (uhast_key_to_index(uhastp, key) != -1)
        return UHAST_OK;

#if 0
    eprintf("uhast_key_to_index did not find...\n");
    
    for (unteger n = 0; n < uhastp->len; n++)
        if (uhastp->data[n]->key == key)
            return UHAST_OK;
#endif
    return UHAST_NOT_FOUND;
}

unteger uhast_key_to_index(uhast *uhastp, uhastkey key) {
    unteger top, bot, mid;

    if (key < uhastp->minkey || key > uhastp->maxkey)
        return -1;

    bot = 0;
    top = uhastp->len;
    mid = bot + ((top - bot) / 2);

    do {
        if (uhastp->data[mid]->key > key)
            top = mid;
        else
            bot = mid;
        mid = bot + ((top - bot) / 2);

        if (top - 1 == bot && uhastp->data[mid]->key != key)
            return -1;
    } while (uhastp->data[mid]->key != key);

    return mid;
}

void uhast_rekey(uhast *uhastp) {
    uhastent *entp;
    unteger index = 0;

    if (!uhastp->first)
        NOPE("uhast_rekey() for an empty uhast");

    entp = uhastp->first;

    do {
        uhastp->data[index] = entp;
        index++;
        entp = entp->next;
    } while (entp != NULL);

    uhastp->data[index] = NULL;
}

unteger uhast_set(uhast *uhastp, char *keyp, void *data, size_t len) {
    uhastent *uhastentp, *where;
    unteger ret;
    uhastkey key;

    if (!keyp || !strlen(keyp))
        return UHAST_BAD_KEY;

    if (uhastp->len == uhastp->alloc) {
        size_t nualloc = uhastp->alloc * 2;
        eprintf("uhast: realloc from %ld to %ld bytes\n",
                uhastp->len * sizeof(uhastent *),
                nualloc * sizeof(uhastent *));
        uhastp->data =
            reallocarray(uhastp->data, nualloc, sizeof(uhastent *));
        if (!uhastp->data)
            NOPE("reallocarray() fail");
        uhastp->alloc = nualloc;
    }

    key               = uhast_hash(keyp);

    uhastentp         = calloc(1, sizeof(uhastent));
    uhastentp->key    = key;
    uhastentp->len    = len;
    uhastentp->keystr = strdup(keyp);

    uhastentp->data   = calloc(1, len);
    memcpy(uhastentp->data, data, len);

    /**
     * this matches the first insertion as well
     */
    if (key < uhastp->minkey || key > uhastp->maxkey) {
        if (key > uhastp->maxkey) {
            uhastp->maxkey = key;
            if (uhastp->last)
                uhastp->last->next = uhastentp;
            uhastentp->prev = uhastp->last;
            uhastp->last    = uhastentp;
            uhastentp->next = NULL;
        }

        if (key < uhastp->minkey) {
            uhastp->minkey = key;
            if (uhastp->first)
                uhastp->first->prev = uhastentp;
            uhastentp->next = uhastp->first;
            uhastp->first   = uhastentp;
            uhastentp->prev = NULL;
        }
    } else {
        for (int i = 0; i < uhastp->len; i++) {
            if (uhastp->data[i]->key == key)
                return UHAST_EXISTS;
            if (uhastp->data[i]->key < key
                && uhastp->data[i]->next->key > key) {
                uhastp->data[i]->next->prev = uhastentp;
                uhastentp->next             = uhastp->data[i]->next;
                uhastp->data[i]->next       = uhastentp;
                uhastentp->prev             = uhastp->data[i]->next;
            }
        }
    }

    uhastp->len++;

    uhast_rekey(uhastp);

    return UHAST_OK;
}

char **uhast_keys(uhast *uhastp) {
    uhastent *entp;
    char **ret, **retp;

    if (!uhastp->len)
        return NULL;

    ret  = calloc(uhastp->len + 1, sizeof(char *));
    retp = ret;
    entp = uhastp->first;

    while (entp) {
        *retp = entp->keystr;
        entp  = entp->next;
        retp++;
    }
    *retp = NULL;

    return ret;
}
