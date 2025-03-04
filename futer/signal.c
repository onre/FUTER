#include "futer.h"
#include "fucros.h"
#include "os.h"

void futer_signal_init(void) {
    int s;

    sigemptyset(&futer->sigset);
    sigaddset(&futer->sigset, SIGALRM);

    s = pthread_sigmask(SIG_BLOCK, &futer->sigset, NULL);
    if (s)
        NOPE("can't block SIGALRM?\n");
}
