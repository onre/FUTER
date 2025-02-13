#include "os.h"
#include "flucky-luke.h"
#include "mem.h"

#include "uhast.h"

int main(int argc, char **argv) {
    uhast *t;
    char *t1, *t2;
    int ret1, ret2;
    
    int testi = 13333;

    #define KEY1 "key00002341"
    #define KEY2 "key00001105"
    #define KEY3 "key99394805"
    #define KEY4 "key0000110c"

    t         = uhast_init();
    
    for (int i = 0; i < testi; i++) {
        char **str, **key;
        key = calloc(1, sizeof(char **));
        str = calloc(1, sizeof(char **));
        asprintf(str, "test%08d", i);
        asprintf(key, "key%08d", testi - i);
        uhast_set(t, *key, *str, strlen(*str));
    }

    ret1 = uhast_got(t, KEY1);
    if (ret1 == UHAST_OK) {
        t1 = (char *) uhast_get(t, KEY1)->data;
	eprintf("%s\n", t1);
    }
    ret2 = uhast_got(t, KEY2);
    if (ret2 == UHAST_OK) {
        t2 = (char *) uhast_get(t, KEY2)->data;
        eprintf("%s\n", t2);
    }
    ret2 = uhast_got(t, KEY3);
    if (ret2 == UHAST_OK) {
	eprintf("SHOULD NOT BE FOUND\n");
        t2 = (char *) uhast_get(t, KEY3)->data;
        eprintf("%s\n", t2);
    } else {
	eprintf("correctly not found\n");
    }
    ret2 = uhast_got(t, KEY4);
    if (ret2 == UHAST_OK) {
	eprintf("SHOULD NOT BE FOUND\n");
    } else {
	eprintf("correctly not found\n");
    }
    eprintf("%ld alloc %ld len\n", t->alloc, t->len);
}
