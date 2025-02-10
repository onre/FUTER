#include "os.h"
#include "flucky-luke.h"

void *flmalloc(size_t size) {
    void *ret;
    ret = malloc(size);

    if (ret)
        return ret;

    NOPE("can't allocate %ld bytes\n", size);
    __builtin_unreachable();
};

void *flcalloc(size_t nmemb, size_t size) {
    void *ret;
    ret = calloc(nmemb, size);

    if (ret)
        return ret;

    NOPE("can't allocate %ld bytes\n", size);
    __builtin_unreachable();
};

