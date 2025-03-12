#include "futer.h"
#include "fucros.h"
#include "print.h"
#include "xcb.h"

void futer_handle_xcb_error(xcb_generic_error_t *error) {
    char x11errstr[256];
    char *x11errstrp;
    const char *minorstrp;
    char *resstrp;

    x11errstrp = x11errstr;

    x11errstrp +=
        sprintf(x11errstr, "XCB: %s",
                xcb_errors_get_name_for_major_code(
                    futer->screen->xcb_errctx, error->major_code));
    minorstrp = xcb_errors_get_name_for_minor_code(
        futer->screen->xcb_errctx, error->major_code,
        error->minor_code);

    if (minorstrp)
        x11errstrp += sprintf(x11errstrp, ": %s", minorstrp);

    resstrp = futer_get_xcb_id_str(error->resource_id);

    if (resstrp)
        x11errstrp += sprintf(x11errstrp, ", caused by: %s", resstrp);

    errorprintf("%s\n", x11errstr);
}


int futer_check_xcb_error(void) {
    xcb_generic_event_t *e;
    xcb_generic_error_t *error;

    while ((e = xcb_poll_for_event(futer->screen->xcb_conn))) {
        switch (e->response_type & ~0x80) {
        case 0:
            error = (xcb_generic_error_t *) e;
            futer_handle_xcb_error(error);
#ifdef FUTER_DEBUG_SIGINT_ON_X11_ERRORS
            kill(getpid(), SIGINT);
#endif
            return 1;
        default:
            break;
        }
        free(e);
    }
    return 0;
}
