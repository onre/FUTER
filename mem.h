#pragma once

#include "os.h"

void *flmalloc(size_t size);
void *flcalloc(size_t nmemb, size_t size);

#if 0 /* fuck, what an idea */

#define calloc(nmemb, size) flcalloc(nmemb, size)
#define malloc(size)        flmalloc(size)

#endif

