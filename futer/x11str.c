#include "futer.h"
#include "../flucky-luke.h"
#include "../os.h"

#define XEVENTMAX 37

const static char *xevent_to_str[XEVENTMAX] = {
    "unused0",          "unused1",         "KeyPress",
    "KeyRelease",       "ButtonPress",     "ButtonRelease",
    "MotionNotify",     "EnterNotify",     "LeaveNotify",
    "FocusIn",          "FocusOut",        "KeymapNotify",
    "Expose",           "GraphicsExpose",  "NoExpose",
    "VisibilityNotify", "CreateNotify",    "DestroyNotify",
    "UnmapNotify",      "MapNotify",       "MapRequest",
    "ReparentNotify",   "ConfigureNotify", "ConfigureRequest",
    "GravityNotify",    "ResizeRequest",   "CirculateNotify",
    "CirculateRequest", "PropertyNotify",  "SelectionClear",
    "SelectionRequest", "SelectionNotify", "ColormapNotify",
    "ClientMessage",    "MappingNotify",   "GenericEvent",
    "LASTEvent",
};

const static char unknown_id[] = "Unknown ID";

const char *futer_xevent_to_str(unsigned int id) {
    if (id >= XEVENTMAX) {
        dprintf(D_WTF "xevent_to_str: %d > XEVENTMAX\n", id);
        return unknown_id;
    }

    return xevent_to_str[id];
}
