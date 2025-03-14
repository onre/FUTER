#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "queue.h"

#include "event.h"
#include "smallstamps.h"

static struct sigaction futer_interval_saalrm;
static struct itimerval futer_interval_it;

static enum futer_interval_state_t futer_interval_state;

static void futer_interval_off(void);
static void futer_interval_on(void);
static void futer_interval_state_apply(void);

static TAILQ_HEAD(futer_interval_action_head, futer_interval_action)
    futer_interval_actions;

static struct futer_interval_action_head *futer_interval_action_headp;

void *futer_interval_thread_run(void *arg) {
    futer_lifecycle_phase_enum lcp;
    futer_thread_t *me;
    int sig;
    int err;

    me = (futer_thread_t *) arg;

    futer_thread_runner_init(me);

    sigaddset(&me->sigset, SIGALRM);

    futer_thread_runner_init_done(me);

    while (1) {
        err = sigwait(&me->sigset, &sig);

        if (err) {
            perror("sigwait");
            continue;
        }

        if (sig != SIGALRM) {
            debugprintf(D_GANGSTA "it's not a real alarm\n");
            continue;
        }

        if (futer_interval_state < FUTER_INTERVAL_INITIALIZED
            || futer_interval_state == FUTER_INTERVAL_PAUSED)
            continue;

        futer_binding_interval_handler(sig);

        futer_interval_iterate_actions();

        futer->stats.ticks++;

#ifdef FUTER_DEBUG_MADNESS
        if (futer->stats.ticks && !(futer->stats.ticks % 100)) {
            if (!(futer->stats.ticks % 1000))
                debugprintf(
                    D_MEGADOPE "%ld iv's handled so far...\n",
                    futer->stats.ticks
                );
            else
                debugprintf(
                    D_DOPE "%ld iv's handled so far...\n",
                    futer->stats.ticks
                );
        } else {
            switch (futer->stats.ticks % 50) {
            case 0:
                debugprintf(D_PAD D_WOW "\r");
                break;
            case 10:
                debugprintf(D_PAD D_YAY "\r");
                break;
            case 20:
                debugprintf(D_PAD D_WHEE "\r");
                break;
            case 30:
                debugprintf(D_PAD D_MEH "\r");
                break;
            case 40:
                debugprintf(D_PAD D_HOORAY "\r");
                break;
            default:
                break;
            }
        }
#endif
    }
}

void futer_interval_init(void) {
    memset(&futer_interval_saalrm, 0, sizeof futer_interval_saalrm);
    memset(&futer_interval_it, 0, sizeof futer_interval_it);

    TAILQ_INIT(&futer_interval_actions);

    futer_thread_create(
        FUTER_THREAD_1NTERVAL,
        futer,
        futer_interval_thread_run,
        "1nterval"
    );

    futer_interval_state = FUTER_INTERVAL_INITIALIZED;
}

void futer_interval_iterate_actions(void) {
    futer_interval_action_t *actionp, *tmpp;
    futer_millis now, effective_now;
    int ret;

    TAILQ_FOREACH_SAFE(
        actionp, &futer_interval_actions, actions, tmpp
    ) {
        now           = millis();
        effective_now = now + (FUTER_TICK_MS / 2);

        if (actionp->next_run >= effective_now) continue;

        if (!actionp->owner) NOPE("ivaction has lost its owner");
        if (!actionp->action) NOPE("ivaction has lost its action");

        INCSTAT(ivactions);

        ret = actionp->action(actionp->owner, actionp->state);

        if (ret || (actionp->flags & FUTER_IVA_ONESHOT)) {
            if (ret)
                debugprintf(
                    D_DOPE "ivaction returned %d, deleting\n", ret
                );
            else
                debugprintf(D_DOPE "ivaction was one shot, deleting\n");

            futer_interval_action_delete(actionp);

            continue;
        }

        actionp->last_run = millis();
        actionp->next_run += actionp->interval;
    }
}

/**
 * schedule periodical or one-shot timed routines
 * @param owner the responsible party
 * @param state arbitratry state pointer
 * @param action the handler. nonzero return will remove ivaction.
 * @param interval interval in millisecs
 * @param flags 
 *
 * the only supported flag is FUTER_IVA_ONESHOT which makes the
 * ivaction run only once.
 */
futer_interval_action_t *futer_interval_action_add(
    void *owner, void *state, int (*action)(void *owner, void *state),
    futer_millis interval, futer_interval_action_flags_enum flags
) {
    futer_interval_action_t *actionp;

    pthread_mutex_lock(&futer->mutex.interval_actions);

    if (!owner) {
        debugprintf(D_DOPE "ivaction add: owner == NULL\n");
        return NULL;
    }
    if (!interval) {
        debugprintf(D_DOPE "ivaction add: interval == 0\n");
        return NULL;
    }
    if (!action) {
        debugprintf(D_DOPE "ivaction add: action == NULL\n");
        return NULL;
    }
    if (interval < FUTER_TICK_MS) {
        debugprintf(
            D_WTF
            "ivaction won't run as often as requested as tick is %d ms\n",
            FUTER_TICK_MS
        );
    }

    calloc_and_check(actionp, 1, sizeof(futer_interval_action_t));

    ONE_OF_FUTYPE(actionp, FUTYPE_IVACTION);

    actionp->owner    = owner;
    actionp->state    = state;
    actionp->action   = action;
    actionp->interval = interval;

    actionp->next_run = millis() + interval;

    actionp->flags    = flags;

    TAILQ_INSERT_HEAD(&futer_interval_actions, actionp, actions);

#ifdef FUTER_DEBUG_INTERVAL_ACTIONS
    {
        char *ownerstr;
        ownerstr = FUPR(owner);
        debugprintf(
            D_MEGADOPE
            "new ivaction! set by %s, interval %ld ms%s" D_ENDHMM,
            ownerstr,
            actionp->interval,
            (actionp->flags & FUTER_IVA_ONESHOT) ? ", one-shot" : ""
        );
        free(ownerstr);
    }
#endif
    pthread_mutex_unlock(&futer->mutex.interval_actions);

    return actionp;
}

/**
 * deletes the ivaction, does not free elements
 * @param actionp 
 */
void futer_interval_action_delete(futer_interval_action_t *actionp) {
    FUCHECK(actionp, FUTYPE_IVACTION);

    pthread_mutex_lock(&futer->mutex.interval_actions);

    TAILQ_REMOVE(&futer_interval_actions, actionp, actions);
    free(actionp);

    pthread_mutex_unlock(&futer->mutex.interval_actions);
}

static void futer_interval_off(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED) return;

    futer_interval_state                  = FUTER_INTERVAL_PAUSED;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = 0;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = 0;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
}

static void futer_interval_on(void) {
    if (futer_interval_state < FUTER_INTERVAL_INITIALIZED) return;

    futer_interval_it.it_value.tv_sec     = 0;
    futer_interval_it.it_value.tv_usec    = FUTER_TICK_MS * 1000;

    futer_interval_it.it_interval.tv_sec  = 0;
    futer_interval_it.it_interval.tv_usec = FUTER_TICK_MS * 1000;

    setitimer(ITIMER_REAL, &futer_interval_it, 0);
    futer_interval_state = FUTER_INTERVAL_RUNNING;
}

futer_interval_state_t
futer_interval_state_set(futer_interval_state_t state) {
    futer_interval_state_t prevstate;

    pthread_mutex_lock(&futer->mutex.interval_state);

    prevstate            = futer_interval_state;

    futer_interval_state = state;
    futer_interval_state_apply();

    pthread_mutex_unlock(&futer->mutex.interval_state);

    return prevstate;
}

void futer_interval_state_reset(futer_interval_state_t state) {
    pthread_mutex_lock(&futer->mutex.interval_state);

    futer_interval_state = state;
    futer_interval_state_apply();

    pthread_mutex_unlock(&futer->mutex.interval_state);
}

static void futer_interval_state_apply(void) {
    if (futer_interval_state == FUTER_INTERVAL_RUNNING)
        futer_interval_on();
    else if (futer_interval_state == FUTER_INTERVAL_PAUSED)
        futer_interval_off();
}
