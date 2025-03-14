#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "xcb.h"

void futer_signal_int_handler(int signum) {
    sigset_t usr2;

    debugprintf(D_GANGSTA "y0 look what I got! it's a SIGINT!\n");

    futer_xcb_shutdown();

    eprintf("-- interrupt signal received, exiting...\n");

    sigemptyset(&usr2);
    sigaddset(&usr2, SIGUSR2);

    if (pthread_sigmask(SIG_BLOCK, &usr2, NULL) == -1)
        NOPE("could not set sigmask at shutdown");

    futer_thread_shutdown();

    futer_quit(0);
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
