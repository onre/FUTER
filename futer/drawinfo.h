#pragma once

#include "futer.h"

/**
 * drawinfo.c
 */
void futer_drawinfo_add_primitive(futer_drawinfo *fdip, void *p);
void futer_drawinfo_add_primitives(futer_drawinfo *fdip,
                                   futer_primitives *fprip);
void futer_drawinfo_stroy(futer_drawinfo *fdip);
void futer_drawinfo_clear_primitives(futer_drawinfo *fdip);
futer_drawinfo *futer_drawinfo_new(size_t n);

void futer_drawinfo_cache_add(futer_drawinfo_cache_t *cache,
                              uint64_t key, futer_drawinfo *fdip);
futer_drawinfo *futer_drawinfo_cache_get(futer_drawinfo_cache_t *cache,
                                         uint64_t key);
void futer_drawinfo_cache_clear(futer_drawinfo_cache_t *cache);
void futer_drawinfo_cache_destroy(futer_drawinfo_cache_t *cache);
futer_drawinfo_cache_t *futer_drawinfo_cache_new(uint16_t n);
