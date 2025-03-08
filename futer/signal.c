#include "futer.h"
#include "fucros.h"
#include "os.h"

void futer_signal_int_handler(int signum) {
    eprintf("-- interrupt signal received, exiting...\n");

    futer_thread_shutdown();

    futer_quit(0);
}

void futer_signal_init(void) {
    struct sigaction intract;

    sigemptyset(&futer->sigset);
    sigaddset(&futer->sigset, SIGALRM);
    sigaddset(&futer->sigset, SIGUSR1);
    sigaddset(&futer->sigset, SIGUSR2);

    if (pthread_sigmask(SIG_BLOCK, &futer->sigset, NULL) == -1)
        NOPE(
            "problem blocking ALRM and USR1 from non-handler threads\n");

    memset(&intract, 0, sizeof(struct sigaction));

    sigemptyset(&intract.sa_mask);
    sigaddset(&intract.sa_mask, SIGINT);
    intract.sa_handler = futer_signal_int_handler;

    if (sigaction(SIGINT, &intract, NULL) == -1)
        NOPE("can't set INT handler");
}
