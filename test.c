#define DEBUG 1

#include "futer/futer.h"
#include "futer/os.h"
#include "futer/lut.h"

int main(int argc, char **argv) {
    futer_string_t *newstr, *newstr2, *newstr3;
    int a, b, c;
    char *p;

    futer_init("");

    debugprintf(
        "polysegment   %d bytes\n", sizeof(futer_polysegment_t)
    );
    debugprintf("segment       %d bytes\n", sizeof(futer_segment_t));
    debugprintf("polyrect      %d bytes\n", sizeof(futer_polyrect_t));
    debugprintf("rect          %d bytes\n", sizeof(futer_rect_t));
    debugprintf("polyfill      %d bytes\n", sizeof(futer_polyfill_t));
    debugprintf("polyline      %d bytes\n", sizeof(futer_polyline_t));

    return 0;
#if 0
    srandom(time(NULL));

    pseg1 = futer_fastpolysegment_new(100);
    pseg2 = futer_fastpolysegment_new(100);

#define RANDINT ((random() & 0xffff) - (random() & 0xffff))

    for (int i = 0; i < 100; i++)
        futer_fastpolysegment_add_segment(
            pseg1, RANDINT, RANDINT, RANDINT, RANDINT
        );

    memcpy(
        &pseg2->segments,
        &pseg1->segments,
        100 * sizeof(futer_segment_t)
    );

    a = random() % 100;
    b = random() % 100;

    debugprintf(
        "pseg1: %d %d\n", pseg1->segments[a].x1, pseg1->segments[a].y1
    );
    debugprintf(
        "pseg2: %d %d\n", pseg2->segments[a].x1, pseg2->segments[a].y1
    );

    pseg2->segments[a].x1 -= 1000;

    debugprintf(
        "pseg1: %d %d\n", pseg1->segments[a].x1, pseg1->segments[a].y1
    );
    debugprintf(
        "pseg2: %d %d\n", pseg2->segments[a].x1, pseg2->segments[a].y1
    );



    return 0;
#endif
}
