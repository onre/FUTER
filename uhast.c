#include "flucky-luke.h"
#include "uhast.h"
#include "mem.h"

static unteger uherr;

uhast *uhast_init(void) {
    uhast *uhastp;

    uhastp = calloc(1, sizeof(uhast));

    uhastp->data = calloc(UHAST_INIT_ALLOC, sizeof(uhastent *));

    uhastp->alloc = UHAST_INIT_ALLOC;
    uhastp->len = 0;
    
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
    unteger ret;

    if (!keyp || !strlen(keyp)) {
	uherr = UHAST_BAD_KEY;
        return NULL;
    }

    key = uhast_hash(keyp);
    
    for (unteger n = 0; n < uhastp->len; n++)
	if (uhastp->data[n]->key == key)
	    return uhastp->data[n];

    uherr = UHAST_NOT_FOUND;
    return NULL;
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

    key = uhast_hash(keyp);
    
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
    
    for (unteger n = 0; n < uhastp->len; n++)
	if (uhastp->data[n]->key == key)
	    return UHAST_OK;
    return UHAST_NOT_FOUND;
}

unteger uhast_set(uhast *uhastp, char *keyp, void *data, size_t len) {
    uhastent *uhastentp, *where;
    unteger ret;
    uhastkey key;

    if (!keyp || !strlen(keyp))
	return UHAST_BAD_KEY;

    if (uhastp->alloc == uhastp->len - 1)
	return UHAST_TABLE_FULL;
    
    key = uhast_hash(keyp);

    uhastentp = calloc(1, sizeof(uhastent));
    uhastentp->key = key;
    uhastentp->len = len;

    uhastentp->data = calloc(1, len);
    memcpy(uhastentp->data, data, len);

    uhastp->data[uhastp->len] = uhastentp;
    uhastp->len++;
    
    return UHAST_OK;
}

void uhast_test(void) {
    uhast *t;
    t = uhast_init();
    uhast_set(t, "kissa", "koira", 6);
    eprintf("%s\n", (char *) uhast_get(t, "kissa")->data);
}

uhastent **uhast_dump(uhast *uhastp) {
    uhastent **ret;
    unteger i;

    if (!uhastp->len)
	return NULL;
    
    ret = calloc(uhastp->len + 1, sizeof(uhastent *));
    
    for (i = 0; i < uhastp->len; i++)
	ret[i] = uhastp->data[i];

    ret[i + 1] = NULL;
    
    return ret;
}
