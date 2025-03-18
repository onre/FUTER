#include "futer.h"
#include "futypes.h"
#include "gfxbuf.h"
#include "hershey.h"
#include "print.h"

typedef struct futer_gfxbuf_type_str {
    const futer_gfxbuf_type_t type;
    const char *desc;
} futer_gfxbuf_type_str_t;

typedef struct futer_gfxbuf_purpose_str {
    const futer_gfxbuf_purpose_t purpose;
    const char *desc;
} futer_gfxbuf_purpose_str_t;

static const futer_gfxbuf_purpose_str_t _gfxbuf_purpose_map[] = {
    {FUTER_GFXBUF_PURPOSE_FRONT, "front"},
    {FUTER_GFXBUF_PURPOSE_BACK, "back"},
    {FUTER_GFXBUF_PURPOSE_SCRATCHPAD, "scratchpad"},
    {FUTER_GFXBUF_PURPOSE_MASK, "mask"},
    {FUTER_GFXBUF_PURPOSE_WINDOW, "window"},
};

#if 0
static const int _gfxbuf_purpose_cnt =
    sizeof _gfxbuf_purpose_map / sizeof(futer_gfxbuf_purpose_str_t);
#endif

void debugprintf_n(char *fmt, ...) {
    char *vastr, *outstr, *outstrp, *timestr;
    struct tm *now_tm;
    time_t now;
    va_list va;

    calloc_and_check(outstr, 1, 1024);
    calloc_and_check(now_tm, 1, sizeof(struct tm));
    calloc_and_check(timestr, 1, 32);
    vastr = NULL;

    va_start(va, fmt);
    vasprintf(&vastr, fmt, va);
    va_end(va);

    outstrp = outstr;

    now     = time(NULL);

    localtime_r(&now, now_tm);

    strftime(timestr, 31, "%H:%M:%S", now_tm);
    outstrp += sprintf(
        outstr,
        "%s [%hx]",
        timestr,
        (unsigned short) ((pthread_self() >> 16) & 0xffff)
    );
    free(timestr);
    free(now_tm);

    outstrp += sprintf(outstrp, "%s" D_NO, vastr);

    fprintf(stderr, "%s", outstr);
    fflush(stderr);
    free(vastr);
    free(outstr);
}

void debugprintf(char *fmt, ...) {
    futer_thread_t *me = futer_thread_self();
    char *vastr, *outstr, *outstrp, *timestr;
    struct tm *now_tm;
    time_t now;
    va_list va;

    calloc_and_check(outstr, 1, 1024);
    calloc_and_check(now_tm, 1, sizeof(struct tm));
    calloc_and_check(timestr, 1, 32);
    vastr = NULL;

    va_start(va, fmt);
    vasprintf(&vastr, fmt, va);
    va_end(va);

    outstrp = outstr;

    now     = time(NULL);

    localtime_r(&now, now_tm);

    strftime(timestr, 31, "%H:%M:%S", now_tm);
    outstrp += sprintf(outstr, "%s", timestr);
    free(timestr);
    free(now_tm);

    if (me && me->name && me->debug_prefix)
        outstrp += sprintf(
            outstrp, " [%s%12s" D_NO "]: ", me->debug_prefix, me->name
        );
    else outstrp += sprintf(outstrp, " ");

    outstrp += sprintf(outstrp, "%s" D_NO, vastr);

    fprintf(stderr, "%s", outstr);
    fflush(stderr);
    free(vastr);
    free(outstr);
}

static const char *fuevent_to_str(futer_event_type type) {
    for (int i = 0; i < futer_event_str_count; i++) {
        if (futer_event_str_map[i].type == type)
            return futer_event_str_map[i].desc;
    }
    return NULL;
}

static const char *futype_to_str(futer_type type) {
    for (int i = 0; i < futer_type_str_count; i++) {
        if (futer_type_str_map[i].type == type)
            return futer_type_str_map[i].desc;
    }
    return NULL;
}

char *futype_str(void *p, int verbosity) {
    futyped *fp;
    futer_drawable_t *fdp;
    futer_generic_t *fgp;
    futer_string_t *fsp;
    futer_drawable_simpletext_t *simpletextp;
    futer_position_t *fpp;
    futer_size_t *fszp;
    futer_thread_t *threadp;
    futer_gfxbuf_t *gfxbufp;
    futer_extents *fexp;
    futer_screen *fscrp;
    futer_window_t *fwp;
    futer_event_t *fep;
    futer_text *ftp;
    futer_button *fbp;
    futer_rect_t *rectp;
    char *ret, *retp;

    fp   = (futyped *) p;

    ret  = malloc(256);

    retp = ret;

    if (verbosity == FUPRINT_TERSE) {
        fgp = (futer_generic_t *) fp;

        if (fp->futype == FUTYPE_NONE || fp->futype > FUTYPE_WINDOW)
            sprintf(ret, "(unknown) %d@%p", fp->futype, fp);
        else {
            switch (fp->futype) {
            case FUTYPE_THREAD:
                threadp = (futer_thread_t *) fp;
                retp += sprintf(
                    ret,
                    "%s%s" D_NO,
                    threadp->debug_prefix,
                    threadp->name
                );
                break;
            case FUTYPE_BUTTON:
            case FUTYPE_SIMPLETEXT:
            case FUTYPE_TEXT:
            case FUTYPE_LABEL:
            case FUTYPE_MENU:
            case FUTYPE_MENUBAR:
            case FUTYPE_MENUITEM:
            case FUTYPE_WINDOW:
            case FUTYPE_GRID:
            case FUTYPE_DRAWSTUFF:
            case FUTYPE_CANVAS:
                fdp = (futer_drawable_t *) fp;
                retp += sprintf(
                    ret,
                    D_U "%s[%d]" D_NO ":",
                    futype_to_str(fdp->futype),
                    fdp->futid
                );
                switch (fp->futype) {
                case FUTYPE_BUTTON:
                    fbp = (futer_button *) fp;
                    retp += sprintf(
                        retp, "\"%s\"", fbp->label->text->bytes
                    );
                    break;
                case FUTYPE_SIMPLETEXT:
                    simpletextp = (futer_drawable_simpletext_t *) fp;
                    if (simpletextp->string) {
                        if (simpletextp->string->len > 10) {
                            retp += sprintf(
                                retp,
                                "\"%.10s...\"",
                                simpletextp->string->bytes
                            );
                        } else {
                            retp += sprintf(
                                retp,
                                "\"%s\"",
                                simpletextp->string->bytes
                            );
                        }
                    } else {
                        retp += sprintf(retp, "(NULL)");
                    }
                    break;
                case FUTYPE_TEXT:
                    ftp = (futer_text *) fp;
                    if (ftp->string) {
                        if (ftp->string->len > 10) {
                            retp += sprintf(
                                retp, "\"%.10s...\"", ftp->string->bytes
                            );
                        } else {
                            retp += sprintf(
                                retp, "\"%s\"", ftp->string->bytes
                            );
                        }
                    } else {
                        retp += sprintf(retp, "(NULL)");
                    }
                    break;
                case FUTYPE_WINDOW:
                    fwp = (futer_window_t *) fp;
                    if (fwp->title && fwp->title->len) {
                        retp +=
                            sprintf(retp, "\"%s\"", fwp->title->bytes);
                    }
                    break;
                default:
                    break;
                }
                break;
            default:
                retp += sprintf(
                    ret, D_U "%s" D_NO, futype_to_str(fp->futype)
                );
                break;
            }
        }
        return ret;
    }

    retp += sprintf(ret, D_U "%s" D_NO, futype_to_str(fp->futype));
    switch (fp->futype) {
        /* non-identifiables */
    case FUTYPE_CHOICE:
    case FUTYPE_CHOICES:
    case FUTYPE_GFXBUF:
    case FUTYPE_OFFSET:
    case FUTYPE_POSITION:
    case FUTYPE_SCREEN:
    case FUTYPE_SIZE:
    case FUTYPE_STRING:
    case FUTYPE_EXTENTS:
    case FUTYPE_WIDGET_CONFIG:
    case FUTYPE_EVENT:
        switch (fp->futype) {
        case FUTYPE_STRING:
            fsp = (futer_string_t *) fp;
            if (!fsp->len) {
                retp += sprintf(retp, " (empty)");
            } else if (fsp->bytes) {
                if (fsp->len > 30) {
                    retp += sprintf(
                        retp,
                        " (%ld bytes) \"%.30s...\" (truncated)",
                        fsp->len,
                        fsp->bytes
                    );
                } else {
                    retp += sprintf(
                        retp,
                        " (%ld bytes) \"%s\"",
                        fsp->len,
                        fsp->bytes
                    );
                }
            } else {
                retp += sprintf(
                    retp,
                    " -- corrupted! length %ld but bytes is NULL",
                    fsp->len
                );
            }
            break;
        case FUTYPE_POSITION:
            fpp = (futer_position_t *) fp;
            retp += sprintf(retp, " (%d, %d)", fpp->x, fpp->y);
            break;
        case FUTYPE_SCREEN:
            fscrp = (futer_screen *) fp;
            retp += sprintf(
                retp,
                " (%d x %d px, %d bpp) -- %d/%d FUTERwindows",
                fscrp->width,
                fscrp->height,
                fscrp->root_depth,
                fscrp->nwindows,
                fscrp->awindows
            );
            break;
        case FUTYPE_SIZE:
            fszp = (futer_size_t *) fp;
            retp +=
                sprintf(retp, " (%d x %d)", fszp->width, fszp->height);
            break;
        case FUTYPE_EXTENTS:
            fexp = (futer_extents *) fp;
            retp += sprintf(
                retp,
                ": up %d dn %d left %d right %d",
                fexp->up,
                fexp->down,
                fexp->left,
                fexp->right
            );
            break;
        case FUTYPE_EVENT:
            fep = (futer_event_t *) fp;
            retp += sprintf(retp, ": %s", fuevent_to_str(fep->type));
            if (fep->type == FUTER_E_BUTTON_PRESS)
                retp += sprintf(
                    retp, "@%d,%d", fep->position->x, fep->position->y
                );
            if (fep->type == FUTER_E_EXPOSED) {
                rectp = (futer_rect_t *) fep->data;
                retp += sprintf(
                    retp,
                    "@%d,%d %dx%d",
                    rectp->x,
                    rectp->y,
                    rectp->width,
                    rectp->height
                );
            }
            if (fep->origin) {
                char *t = FUPR(fep->origin);
                retp += sprintf(retp, " from %s", t);
                free(t);
            }
            if (fep->target) {
                char *t = FUPR(fep->target);
                retp += sprintf(retp, " to %s", t);
                free(t);
            }
            if (fep->when)
                retp += sprintf(
                    retp, ", sent %ld ms ago", millis() - fep->when
                );
            break;
        case FUTYPE_GFXBUF:
            gfxbufp = (futer_gfxbuf_t *) fp;
            if (gfxbufp->owner) {
                char *t = FUPR(gfxbufp->owner);
                retp += sprintf(retp, ":%s", t);
                free(t);
            }
            retp += sprintf(
                retp, ":%s", _gfxbuf_purpose_map[gfxbufp->purpose].desc
            );
            break;
        default:
            break;
        }
        break;
    case FUTYPE_DRAWINFO:
    case FUTYPE_KEYMAP:
    case FUTYPE_STATE:
    case FUTYPE_STYLE:
        fgp = (futer_generic_t *) fp;
        retp += sprintf(retp, "[%d]", fgp->futid);
        switch (fp->futype) {
        case FUTYPE_DRAWINFO:
        case FUTYPE_KEYMAP:
        case FUTYPE_STATE:
        case FUTYPE_STYLE:
        default:
            break;
        }
        break;
    case FUTYPE_BUTTON:
    case FUTYPE_TEXT:
    case FUTYPE_SIMPLETEXT:
    case FUTYPE_LABEL:
    case FUTYPE_MENU:
    case FUTYPE_MENUBAR:
    case FUTYPE_MENUITEM:
    case FUTYPE_WINDOW:
    case FUTYPE_GRID:
    case FUTYPE_DRAWSTUFF:
    case FUTYPE_CANVAS:
        fdp = (futer_drawable_t *) fp;
        retp += sprintf(retp, "[%d]", fdp->futid);
        switch (fdp->futype) {
        case FUTYPE_BUTTON:
            fbp = (futer_button *) fp;
            retp += sprintf(retp, "\"%s\"", fbp->label->text->bytes);
            break;
        case FUTYPE_SIMPLETEXT:
            simpletextp = (futer_drawable_simpletext_t *) fp;
            if (simpletextp->string) {
                if (simpletextp->string->len > 20) {
                    retp += sprintf(
                        retp, "\"%.20s...\"", simpletextp->string->bytes
                    );
                } else {
                    retp += sprintf(
                        retp, "\"%s\"", simpletextp->string->bytes
                    );
                }
            } else {
                retp += sprintf(retp, "(NULL)");
            }
            break;
        case FUTYPE_TEXT:
            ftp = (futer_text *) fp;
            if (ftp->string) {
                if (ftp->string->len > 20) {
                    retp += sprintf(
                        retp, "\"%.20s...\"", ftp->string->bytes
                    );
                } else {
                    retp += sprintf(retp, "\"%s\"", ftp->string->bytes);
                }
            } else {
                retp += sprintf(retp, "(NULL string?)");
            }
            break;
        case FUTYPE_WINDOW:
            fwp = (futer_window_t *) fp;
            if (fwp->title && fwp->title->len) {
                retp += sprintf(retp, "\"%s\"", fwp->title->bytes);
            }
            retp += sprintf(
                retp, " [%d/%d]", fwp->nchildren, fwp->achildren
            );
            if (verbosity == FUPRINT_EXTRA_VERBOSE)
                retp += sprintf(
                    retp,
                    " draw %d error %d",
                    fwp->state->draw,
                    fwp->state->error
                );
            break;
        default:
            break;
        }
        if (fdp->size)
            retp += sprintf(
                retp, ", %dx%d", fdp->size->width, fdp->size->height
            );
        if (fdp->position)
            retp += sprintf(
                retp,
                " @%d,%d eff@%d,%d",
                fdp->position->x,
                fdp->position->y,
                fdp->position->eff_x,
                fdp->position->eff_y
            );
        if (verbosity == FUPRINT_EXTRA_VERBOSE && fdp->state)
            retp += sprintf(
                retp,
                " state %d %d %d %d",
                fdp->state->pointer,
                fdp->state->draw,
                fdp->state->event,
                fdp->state->error
            );
        if (verbosity == FUPRINT_EXTRA_VERBOSE && fdp->_drawinfo) {
            retp += sprintf(
                retp,
                " %ld/%ld primitives",
                fdp->_drawinfo->primitives->nprimitives,
                fdp->_drawinfo->primitives->aprimitives
            );
        } else retp += sprintf(retp, " (no drawinfo)");
        break;
    case FUTYPE_FUTER:
        break;
    case FUTYPE_NONE:
    default:
        retp += sprintf(ret, "(unknown [%d]@%p)", fp->futype, fp);
    };
    return ret;
}
