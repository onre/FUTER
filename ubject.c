#include <stdlib.h>

#include "ui.h"
#include "ubject.h"

ubject **urbjects;
int nurbjects;

void ubjinit(void) {
    ubjectt state;
    ubjectt integer;
    ubjectt string;
    ubjectt uframe;

    state.name = "state";
    state.desc = "true, false, filenotfound";
    state.fmt = "=> %s";

    integer.name = "integer";
    integer.desc = "64 bit signed integer";
    integer.fmt = "%ld";

    string.name = "string";
    string.desc = "string";
    string.fmt = "\"%s\"";

    uframe.name = "uframe";
    uframe.desc = "a marker to which you can go back";
    uframe.fmt = "-=>%s<=-";

    urbjects = malloc(sizeof(ubjectt *) * 1024);
nurbjects = 0;
}

ubject *ubjetreg(ubjectt *type) {
    
}
