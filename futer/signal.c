#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "xcb.h"

static void futer_actually_quit(void) {
    sigset_t usr2;

    FUTER_SET_LCP(FUTER_LCP_DYING);

    futer_xcb_shutdown();

    sigemptyset(&usr2);
    sigaddset(&usr2, SIGUSR2);

    if (pthread_sigmask(SIG_BLOCK, &usr2, NULL) == -1)
        NOPE("could not set sigmask at shutdown");

    futer_thread_shutdown();

    futer_draw_print_stats();
    futer_print_stats();

    debugprintf("\n\n\t\t" D_WOW "see you! " D_WOW "\n\n");

    exit(futer->retval);
    __builtin_unreachable();
}

static void futer_signal_int_handler(int signum) {
    debugprintf(D_GANGSTA "y0 look what I got! it's a SIGINT!\n");

    futer->retval = 0;

    futer_actually_quit();
}

void futer_signal_init(void) {
    struct sigaction intract;

    sigemptyset(&futer->sigset);
    sigaddset(&futer->sigset, SIGALRM);
    sigaddset(&futer->sigset, SIGUSR1);

    if (pthread_sigmask(SIG_BLOCK, &futer->sigset, NULL) == -1)
        NOPE("problem blocking ALRM and USR1 from non-handler threads\n"
        );

    memset(&intract, 0, sizeof(struct sigaction));

    sigemptyset(&intract.sa_mask);
    sigaddset(&intract.sa_mask, SIGINT);
    intract.sa_handler = futer_signal_int_handler;

    if (sigaction(SIGINT, &intract, NULL) == -1)
        NOPE("can't set INT handler");
}

void futer_quit(int retval) {
    futer->retval = retval;
    if (futer_thread_self()->type != FUTER_THREAD_MA1N)
        pthread_kill(
            futer_systhread_get(FUTER_THREAD_MA1N)->thread_id, SIGINT
        );
    else futer_actually_quit();
}

void futer_panic(char *why) {
    eprintf("\n\nSuddenly, the dungeon collapses!\n");
    eprintf("Do you want your posssessions identified? \n\n");
    eprintf(" a ........ %s\n", why);
    eprintf("\n\n");

    exit(254);
    __builtin_unreachable();
}
