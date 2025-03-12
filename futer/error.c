#include "futer.h"
#include "fucros.h"
#include "print.h"
#include "xcb.h"

void futer_handle_xcb_error(xcb_generic_error_t *error) {
    eprintf("?? X11 error! ");
    switch (error->error_code) {
    case 1:
        eprintf("BadRequest (no such code): ");
        break;
    case 2:
        eprintf("BadValue (int out of range): ");
        break;
    case 3:
        eprintf("BadWindow (not a window): ");
        break;
    case 4:
        eprintf("BadPixmap (not a pixmap): ");
        break;
    case 5:
        eprintf("BadAtom (not an atom): ");
        break;
    case 6:
        eprintf("BadCursor (not a cursor): ");
        break;
    case 7:
        eprintf("BadFont (not a font): ");
        break;
    case 8:
        eprintf("BadMatch (parameter mismatch): ");
        break;
    case 9:
        eprintf("BadDrawable (not a pixmap or a window): ");
        switch (error->major_code) {
        case 55:
            eprintf("CreateGC: minor %d resid %d\n", error->minor_code,
                    error->resource_id);
            return;
        case 56:
            eprintf("ChangeGC: minor %d resid %d\n", error->minor_code,
                    error->resource_id);
            return;
        default:
            eprintf("major_code %d minor_code %d resource_id %d\n",
                    error->major_code, error->minor_code,
                    error->resource_id);
            return;
        }
    case 10:
        eprintf("Access (depends on context): ");
        break;
    case 11:
        eprintf("Alloc (insufficient resources): ");
        break;
    case 12:
        eprintf("Colormap (no such colormap): ");
        break;
    case 13:
        eprintf("GContext (not a colormap): ");
        if (error->major_code == 65)
            eprintf("PolyLine: ");
        break;
    case 14:
        eprintf("IDChoice (choice not in range or already used): ");
        break;
    case 15:
        eprintf("Name (font or color does not exist): ");
        break;
    case 16:
        eprintf("Length (incorrect length): ");
        break;
    case 17:
        eprintf("Implementation (server is defective): ");
        break;
    default:
        eprintf("Unknown (no idea): ");
    }
    eprintf("major_code %d minor_code %d resource_id %d\n",
            error->major_code, error->minor_code, error->resource_id);

    if (error->resource_id) {
        futer_xcb_id_t *fxip;

        fxip = futer_get_xcb_id_owner(error->resource_id);
        if (fxip && fxip->owner) {
            char *ownerstr;
            ownerstr = FUPRINT(fxip->owner);
            debugprintf(D_GANGSTA
                        "I ain't no snitchin' but it mighta been %s\n",
                        ownerstr);
            free(ownerstr);
            debugprintf(D_ANGSTA "...I hear dey b uzin' it fa %d...\n",
                        fxip->usage);
        } else {
            debugprintf(D_ANGSTA "...diz un ran...\n");
        }
    }
}

int futer_check_xcb_error(void) {
    xcb_generic_event_t *e;
    xcb_generic_error_t *error;

    while ((e = xcb_poll_for_event(futer->screen->xcb_conn))) {
        switch (e->response_type & ~0x80) {
        case 0:
            error = (xcb_generic_error_t *) e;
            futer_handle_xcb_error(error);
            return 1;
        default:
            return 0;
        }
        free(e);

#ifdef FUTER_DEBUG_SIGINT_ON_X11_ERRORS
        kill(getpid(), SIGINT);
#endif
    }
}
