#include <stdio.h>

#include "u.h"
#include "ubject.h"

int main(int argc, char **argv) {
    if (!u_init(argc, argv))
	u_repl();
    return 0;
}
