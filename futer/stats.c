#include "futer.h"
#include "os.h"
#include "xcb.h"
#include "futypes.h"
#include "fucros.h"

void futer_print_stats(void) {
    eprintf("\n  ...so, all in all,\n");
    eprintf(
        "    in the %ld seconds of glory,\n",
        time(NULL) - futer->started
    );
    eprintf("        the following took place:\n\n");
    eprintf(
        "                       %8ld ticks tocked\n", futer->stats.ticks
    );
    if (futer->stats.ivactions)
        eprintf(
            "                       %8ld iv actions taken\n",
            futer->stats.ivactions
        );
    eprintf(
        "                       %8ld XCB ids generated\n",
        futer->stats.xcbids
    );
    eprintf(
        "                       %8ld threads kicked off\n",
        futer->stats.threads
    );
    eprintf(
        "                       %8ld XCB events received\n",
        futer->stats.xcbevents
    );
    if (futer->stats.luts)
        eprintf(
            "                       %8hu lookup tables calculated\n",
            futer->stats.luts
        );
    if (futer->stats.cached_luts)
        eprintf(
            "                       %8ld lookup tables served from cache\n",
            futer->stats.cached_luts
        );
    if (futer->stats.dichits)
        eprintf(
            "                       %8ld drawinfo cache hits\n",
            futer->stats.dichits
        );
    if (futer->stats.dicmisses)
        eprintf(
            "                       %8ld drawinfo cache misses\n",
            futer->stats.dicmisses
        );
    eprintf(
        "                       %8ld internal events processed\n",
        futer->stats.events
    );
#if 0
    eprintf(
        "                       %8ld kicks directed at poor even7runner :(\n",
        futer->stats.eventrunnerwakeups
    );
    eprintf("                              0 fucks given\n");
#endif
}
