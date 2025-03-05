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
