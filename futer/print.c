#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

static const char *futype_to_str[] = FUTYPE_STRINGS;

char *futype_str(futyped *fp) {
    futer_drawable *fdp;
    futer_generic *fgp;
    futer_string *fsp;
    futer_position *fpp;
    futer_size *fszp;
    futer_screen *fscrp;
    futer_window *fwp;
    char *ret, *retp;

    ret  = malloc(256);

    retp = ret;

    switch (fp->futype) {
    case FUTYPE_EVENT:
    case FUTYPE_OFFSET:
    case FUTYPE_POSITION:
    case FUTYPE_SCREEN:
    case FUTYPE_SIZE:
    case FUTYPE_WIDGET_CONFIG:
    case FUTYPE_WINDOW_CONFIG:
        *retp += sprintf(ret, "%s", futype_to_str[fp->futype]);
        switch (fp->futype) {
        case FUTYPE_STRING:
            fsp = (futer_string *) fp;
            if (!fsp->len) {
                *retp += sprintf(retp, ", empty");
            } else if (fsp->bytes) {
                if (fsp->len > 30) {
                    *retp += sprintf(
                        retp,
                        ", length %ld bytes: \"%.30s...\" (truncated)",
                        fsp->len, fsp->bytes);
                } else {
                    *retp += sprintf(retp, ", length %ld bytes: \"%s\"",
                                     fsp->len, fsp->bytes);
                }
            } else {
                *retp += sprintf(
                    retp, ", corrupted! length %ld but bytes is NULL",
                    fsp->len);
            }
            break;
        case FUTYPE_POSITION:
            fpp = (futer_position *) fp;
            *retp += sprintf(retp, ", at %d, %d", fpp->x, fpp->y);
            break;
        case FUTYPE_SCREEN:
            fscrp = (futer_screen *) fp;
            *retp += sprintf(
                retp, ", %d x %d px %d bpp -- %d/%d FUTERwindows",
                fscrp->width, fscrp->height, fscrp->root_depth,
                fscrp->nwindows, fscrp->awindows);
            break;
        case FUTYPE_SIZE:
            fszp = (futer_size *) fp;
            *retp += sprintf(retp, ", dimensions %d x %d", fszp->width,
                             fszp->height);
            break;
        default:
            break;
        }
        break;
    case FUTYPE_COLORMAP:
    case FUTYPE_DRAWINFO:
    case FUTYPE_KEYMAP:
    case FUTYPE_STATE:
    case FUTYPE_STYLE:
    case FUTYPE_WINDOW:
        fgp = (futer_generic *) fp;
        *retp += sprintf(ret, "Item %s (%d)",
                         futype_to_str[fgp->futype], fgp->futid);
        switch (fp->futype) {
        case FUTYPE_WINDOW:
            fwp = (futer_window *) fp;
            *retp +=
                sprintf(retp, ", %d/%d children, wstate %d, error %d",
                        fwp->nchildren, fwp->achildren, fwp->wstate,
                        fwp->error);
            break;
        case FUTYPE_COLORMAP:
        case FUTYPE_DRAWINFO:
        case FUTYPE_KEYMAP:
        case FUTYPE_STATE:
        case FUTYPE_STYLE:
        default:
            break;
        }
        *retp += sprintf(retp, "\n");

        break;
    case FUTYPE_BUTTON:
    case FUTYPE_LABEL:
    case FUTYPE_MENU:
    case FUTYPE_MENUBAR:
    case FUTYPE_MENUITEM:
        fdp = (futer_drawable *) fp;
        *retp += sprintf(ret, "Drawable %s (%d)",
                         futype_to_str[fdp->futype], fdp->futid);
        if (fdp->size)
            *retp += sprintf(retp, ", size: %dx%d", fdp->size->width,
                             fdp->size->height);
        if (fdp->position)
            *retp +=
                sprintf(retp, ", x %d y %d effx %d effy %d",
                        fdp->position->x, fdp->position->y,
                        fdp->position->eff_x, fdp->position->eff_y);
        if (fdp->state)
            *retp += sprintf(retp, ", state %d %d %d %d",
                             fdp->state->pointer, fdp->state->draw,
                             fdp->state->event, fdp->state->error);
        if (fdp->_drawinfo) {
            *retp += sprintf(retp, ", DrawInfo %ld/%ld primitives",
                             fdp->_drawinfo->primitives->nprimitives,
                             fdp->_drawinfo->primitives->aprimitives);
        } else
            *retp += sprintf(retp, "no drawinfo");
        break;
    case FUTYPE_NONE:
    default:
        *retp += sprintf(ret, "(unknown [%d]@%p)", fp->futype, fp);
    };
    return ret;
}

void futer_print_futyped(futyped *fp) {
    futer_drawable *fdp;
    futer_generic *fgp;
    futer_string *fsp;
    futer_position *fpp;
    futer_size *fszp;
    futer_screen *fscrp;
    futer_window *fwp;

    switch (fp->futype) {
    case FUTYPE_EVENT:
    case FUTYPE_OFFSET:
    case FUTYPE_POSITION:
    case FUTYPE_SCREEN:
    case FUTYPE_SIZE:
    case FUTYPE_STRING:
    case FUTYPE_WIDGET_CONFIG:
    case FUTYPE_WINDOW_CONFIG:
        eprintf("++     Item: %s", futype_to_str[fp->futype]);
        switch (fp->futype) {
        case FUTYPE_STRING:
            fsp = (futer_string *) fp;
            if (!fsp->len) {
                eprintf(", empty");
            } else if (fsp->bytes) {
                if (fsp->len > 30) {
                    eprintf(
                        ", length %ld bytes: \"%.30s...\" (truncated)",
                        fsp->len, fsp->bytes);
                } else {
                    eprintf(", length %ld bytes: \"%s\"", fsp->len,
                            fsp->bytes);
                }
            } else {
                eprintf(", corrupted! length %ld but bytes is NULL",
                        fsp->len);
            }
            break;
        case FUTYPE_POSITION:
            fpp = (futer_position *) fp;
            eprintf(", at %d, %d", fpp->x, fpp->y);
            break;
        case FUTYPE_SCREEN:
            fscrp = (futer_screen *) fp;
            eprintf(", %d x %d px %d bpp -- %d/%d FUTERwindows",
                    fscrp->width, fscrp->height, fscrp->root_depth,
                    fscrp->nwindows, fscrp->awindows);
            break;
        case FUTYPE_SIZE:
            fszp = (futer_size *) fp;
            eprintf(", dimensions %d x %d", fszp->width, fszp->height);
            break;
        default:
            break;
        }
        eprintf("\n");
        break;
    case FUTYPE_COLORMAP:
    case FUTYPE_DRAWINFO:
    case FUTYPE_KEYMAP:
    case FUTYPE_STATE:
    case FUTYPE_STYLE:
    case FUTYPE_WINDOW:
        fgp = (futer_generic *) fp;
        eprintf("++     Item: %s (%d)", futype_to_str[fgp->futype],
                fgp->futid);
        switch (fp->futype) {
        case FUTYPE_WINDOW:
            fwp = (futer_window *) fp;
            eprintf(", %d/%d children, wstate %d, error %d",
                    fwp->nchildren, fwp->achildren, fwp->wstate,
                    fwp->error);
            break;
        case FUTYPE_COLORMAP:
        case FUTYPE_DRAWINFO:
        case FUTYPE_KEYMAP:
        case FUTYPE_STATE:
        case FUTYPE_STYLE:
        default:
            break;
        }
        eprintf("\n");

        break;
    case FUTYPE_BUTTON:
    case FUTYPE_LABEL:
    case FUTYPE_MENU:
    case FUTYPE_MENUBAR:
    case FUTYPE_MENUITEM:
        fdp = (futer_drawable *) fp;
        eprintf("++ Drawable: %s, futid %d\n",
                futype_to_str[fdp->futype], fdp->futid);
        if (fdp->size)
            eprintf("++     Size: width %d, height %d\n",
                    fdp->size->width, fdp->size->height);
        else
            eprintf("++     Size: NULL\n");
        if (fdp->position)
            eprintf("++ Position: x %d, y %d\n", fdp->position->x,
                    fdp->position->y);
        else
            eprintf("++ Position: NULL\n");
        if (fdp->state)
            eprintf("++    State: %d %d %d %d\n", fdp->state->pointer,
                    fdp->state->draw, fdp->state->event,
                    fdp->state->error);
        else
            eprintf("++    State: NULL\n");
        if (fdp->_drawinfo) {
            futer_polyline **fplp;
            futer_polyfill **fpfp;
            int cnt;
            eprintf("++ DrawInfo: ");

#if 0
            if (!fdp->_drawinfo->polyfills)
                eprintf("polyfills NULL (not normal), ");
            else {
                fpfp = fdp->_drawinfo->polyfills;
                while (*fpfp) {
                    cnt++;
                    fpfp++;
                }
                eprintf("%d polyfills, ", cnt);
            }
            if (!fdp->_drawinfo->polylines)
                eprintf("polylines NULL (not normal) ");
            else {
                fplp = fdp->_drawinfo->polylines;
                while (*fplp) {
                    cnt++;
                    fplp++;
                }
                eprintf("%d polylines ", cnt);
        }
        eprintf("\n");
#endif
        } else
            eprintf("++ DrawInfo: NULL\n");
        break;
    case FUTYPE_NONE:
    default:
        eprintf("?? Unknown futype %d\n", fp->futype);
    };
}
