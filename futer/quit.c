#include "futer.h"
#include "os.h"
#include "futypes.h"
#include "fucros.h"

void futer_print_stats(void) {
    eprintf("\n  ...so, all in all,\n");
    eprintf("    in the %ld seconds of glory,\n",
            time(NULL) - futer->started);
    eprintf("        the following took place:\n\n");
    eprintf("                       %8ld ticks tocked\n",
            futer->stats.ticks);
    eprintf("                       %8ld iv actions taken\n",
            futer->stats.ivactions);
    eprintf("                       %8ld XCB ids generated\n",
            futer->stats.xcbids);
    eprintf("                       %8ld threads kicked off\n",
            futer->stats.threads);
    eprintf("                       %8ld XCB events received\n",
            futer->stats.xcbevents);
    eprintf("                       %8hu lookup tables calculated\n",
            futer->stats.luts);
    eprintf(
        "                       %8ld lookup tables served from cache\n",
        futer->stats.cached_luts);
#if 0
    eprintf("                       %8ld drawinfo cache hits\n",
            futer->stats.dichits);
    eprintf("                       %8ld drawinfo cache misses\n",
            futer->stats.dicmisses);
#endif
    eprintf("                       %8ld internal events processed\n",
            futer->stats.events);
    eprintf(
        "                       %8ld kicks directed at poor even7runner :(\n",
        futer->stats.eventrunnerwakeups);
#if 0
    eprintf("                              0 fucks given\n");
#endif
}

void futer_panic(char *why) {
    eprintf("\n\nSuddenly, the dungeon collapses!\n");
    eprintf("Do you want your posssessions identified? \n\n");
    eprintf(" a ........ %s\n", why);
    eprintf("\n\n");

    exit(254);
    __builtin_unreachable();
}

void futer_quit(int retval) {
    if (futer->screen)
        for (int i = 0; i < futer->screen->nwindows; i++) {
            xcb_unmap_window(futer->screen->xcb_conn,
                             futer->screen->windows[i]->xcb_window);
        }

    FUTER_SET_LCP(FUTER_LCP_XCB_DISCONNECTED);

    if (futer->screen)
        xcb_disconnect(futer->screen->xcb_conn);

    FUTER_SET_LCP(FUTER_LCP_DYING);

    futer_draw_print_stats();
    futer_print_stats();

    debugprintf("\n\t\t" D_WOW "kthxbai " D_WOW "\n\n");

    exit(retval);
    __builtin_unreachable();
}
