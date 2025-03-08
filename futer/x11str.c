#include "futer.h"
#include "fucros.h"

const static char *xevent_str_map[] = {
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

const static uint8_t xevent_str_map_count =
    sizeof(xevent_str_map) / sizeof(const char *);

const static char unknown_id[] = "Unknown ID";

const char *futer_xevent_to_str(unsigned int sequence) {
    if (sequence >= xevent_str_map_count) {
        debugprintf(D_WTF "xevent_to_str: %d sure is a lot\n",
                    sequence);
        return unknown_id;
    }

    return xevent_str_map[sequence];
}
