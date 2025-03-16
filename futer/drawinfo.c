#include "futer.h"
#include "fucros.h"
#include "hershey.h"

#include "drawinfo.h"

futer_drawinfo_t *futer_drawinfo_copy(futer_drawinfo_t *srcdip) {
    futer_drawinfo_t *dstdip;

    FUCHECK(srcdip, FUTYPE_DRAWINFO);

    dstdip                  = futer_drawinfo_new(0);

    dstdip->size->width     = srcdip->size->width;
    dstdip->size->height    = srcdip->size->height;

    dstdip->position->x     = srcdip->position->x;
    dstdip->position->y     = srcdip->position->y;
    dstdip->position->eff_x = srcdip->position->eff_x;
    dstdip->position->eff_y = srcdip->position->eff_y;

    dstdip->primitives      = futer_primitives_copy(srcdip->primitives);

    dstdip->bg              = srcdip->bg;
    dstdip->flags           = srcdip->flags;

    return dstdip;
}

/*
 * dumps primitives to given drawinfo and free fprip. primitives are
 * freed by whoever draws them.
 */
void futer_drawinfo_add_primitives(
    futer_drawinfo_t *fdip, futer_primitives_t *fprip
) {
    FUCHECK(fprip, FUTYPE_PRIMITIVELIST);
    for (int i = 0; i < fprip->nprimitives; i++)
        futer_drawinfo_add_primitive(fdip, fprip->primitives[i]);
    futer_primitives_destroy(fprip);
}

void futer_drawinfo_add_primitive(futer_drawinfo_t *fdip, void *p) {
    futer_primitive *fp;
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    fp = (futer_primitive *) p;
    FUCHECK_PRIMITIVE(fp);
    futer_primitives_add(fdip->primitives, fp);
}

futer_drawinfo_t *futer_drawinfo_new(size_t n) {
    futer_drawinfo_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_drawinfo_t));
    ONE_OF_FUTYPE(ret, FUTYPE_DRAWINFO);

    if (n) ret->primitives = futer_primitives_new(n);
    else ret->primitives = NULL;

    ret->size     = futer_size_new(0, 0);
    ret->position = futer_position_new(0, 0);

    return ret;
}

void futer_drawinfo_stroy(futer_drawinfo_t *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    free(fdip->primitives);
    free(fdip);
}

/**
 * wrap the primitives.c function to have the free() logic in one place only
 */
void futer_drawinfo_clear_primitives(futer_drawinfo_t *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_primitives_clear(fdip->primitives);
}


#if 0

/* someday, do this. idea is to calculate what goes thru the box and
   clip */
futer_drawinfo *futer_drawinfo_copy(futer_drawinfo *srcp, int16_t x,
                                    int16_t y, uint16_t width,
                                    uint16_t height) {
    futer_drawinfo *dstp;

    dstp = futer_drawinfo_new(22);

    for (int i = 0; i < srcp->primitives->nprimitives; i++)
	;


    
    return dstp;
}
#endif



#if 0
futer_generic **futer_drawinfo_new_primitives(size_t n) {
    futer_generic **ret;

    calloc_and_check(ret, (n ? n : FUTER_INITIAL_DRAWABLES),
                     sizeof(futer_generic *));
    return ret;
}

/**
 * attempt to free all primitives and the primitive list
 */
void futer_drawinfo_zero_primitives(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_drawinfo_clear_primitives(fdip);
    free(fdip->primitives);
    fdip->nprimitives = 0;
    fdip->aprimitives = 0;
}

/**
 * attempt to free all primitives, then set all primitive
 * list entries to zero
 */
void futer_drawinfo_clear_primitives(futer_drawinfo *fdip) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    for (int i = 0; i < fdip->nprimitives; i++)
        if (fdip->primitives[i])
            free(fdip->primitives[i]);

    memset(fdip->primitives, 0,
           fdip->aprimitives * sizeof(futer_generic *));
    fdip->nprimitives = 0;
}

/**
 * clear and reallocate the primitive list.
 */
void futer_drawinfo_reallocate_primitives(futer_drawinfo *fdip,
                                          size_t n) {
    FUCHECK(fdip, FUTYPE_DRAWINFO);

    futer_drawinfo_clear_primitives(fdip);

    reallocarray_and_check(fdip->primitives,
                           n ? n : FUTER_INITIAL_DRAWABLES,
                           sizeof(futer_generic *));
    fdip->aprimitives = n ? n : FUTER_INITIAL_DRAWABLES;

    futer_drawinfo_clear_primitives(fdip);
}
#endif

void futer_drawinfo_cache_add(
    futer_drawinfo_cache_t *cache, uint64_t key, futer_drawinfo_t *fdip
) {
    futer_drawinfo_cache_entry_t *entryp;
    if (cache->nentries == cache->aentries)
        reallocarray_and_check(
            cache->entries,
            (cache->aentries *= 2),
            sizeof(futer_drawinfo_cache_entry_t *)
        );

    calloc_and_check(entryp, 1, sizeof(futer_drawinfo_cache_entry_t));
    entryp->key                     = key;
    entryp->drawinfo                = fdip;

    cache->entries[cache->nentries] = entryp;
    cache->nentries++;
}

futer_drawinfo_t *
futer_drawinfo_cache_get(futer_drawinfo_cache_t *cache, uint64_t key) {
    for (int i = 0; i < cache->nentries; i++)
        if (cache->entries[i]->key == key
            && cache->entries[i]->drawinfo) {
            INCSTAT(dichits);
            return cache->entries[i]->drawinfo;
        }
    INCSTAT(dicmisses);

    return NULL;
}

void futer_drawinfo_cache_clear(futer_drawinfo_cache_t *cache) {
    for (int i = 0; i < cache->nentries; i++) {
        futer_drawinfo_clear_primitives(cache->entries[i]->drawinfo);
        futer_drawinfo_stroy(cache->entries[i]->drawinfo);
    }
}

void futer_drawinfo_cache_destroy(futer_drawinfo_cache_t *cache) {
    for (int i = 0; i < cache->nentries; i++) {
        if (cache->entries[i]->drawinfo) {
            futer_drawinfo_clear_primitives(cache->entries[i]->drawinfo
            );
            futer_drawinfo_stroy(cache->entries[i]->drawinfo);
        }
        free(cache->entries[i]);
    }
    free(cache->entries);
    free(cache);
}


futer_drawinfo_cache_t *futer_drawinfo_cache_new(uint16_t n) {
    futer_drawinfo_cache_t *cache;

    calloc_and_check(cache, 1, sizeof(futer_drawinfo_cache_t));

    if (n) {
        calloc_and_check(
            cache->entries, n, sizeof(futer_drawinfo_cache_entry_t *)
        );
        cache->aentries = n;
    } else {
        calloc_and_check(
            cache->entries,
            FUTER_INITIAL_ANYTHING,
            sizeof(futer_drawinfo_cache_entry_t *)
        );
        cache->aentries = FUTER_INITIAL_ANYTHING;
    }

    return cache;
}
