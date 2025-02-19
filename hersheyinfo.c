#include "flucky-luke.h"
#include "os.h"
#include "hershey.h"


/**
 * occidental ascii caps 88 onwards
 * non-caps 166 onwards
 * then alpha beta gamma delta etc
 * 251 onwards numbers 0123456789.,:;!?'"degree@/()|-+=x*smalldot`'arrow#&¤
 * 
 */

int main(int argc, char **argv) {
    static int n;

    hershey_init(NULL);

    if (argc < 2) {
	eprintf("usage: hersheyinfo index [index]\n\n");
	eprintf("index is numeric index in the hershey font file.\n");
	exit(-1);
    }

    while (++n < argc) {
        hershey_glyph_print_info_by_index(atoi(argv[n]));
	eprintf(" --\n");
    }

    exit(0);
}
