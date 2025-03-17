#pragma once

#include "os.h"
#include "funum.h"
#include "queue.h"
#include "fucros.h"

/**
 * all the simple typedefs should go here.
 */

typedef uint8_t futer_smallindex_t;
typedef uint16_t futer_mediumindex_t;
typedef uint32_t futer_largeindex_t;

typedef uint16_t futer_tabindex_order_t;
typedef uint32_t futid_t;

typedef xcb_gcontext_t futer_pen_t;

typedef uint8_t futer_bpp_t;

typedef uint32_t futer_rgb_t;
typedef uint8_t futer_line_width_t;

typedef uint16_t futer_palette_index_t;

typedef uint16_t futer_scale_factor_t;
typedef uint16_t futer_zoom_factor_t;

typedef uint64_t futer_seconds;
typedef uint64_t futer_millis;
typedef uint64_t futer_micros;
typedef uint64_t futer_nanos;

/**
 * an attempt to keep track of what is what.
 *
 * FU_TYPED has a futype,
 * FU_IDENTIFIABLE has a futype and a futid,
 * FU_DRAWABALE is a widget really,
 *
 */
typedef enum futer_type {
    FUTYPE_NONE,
    FUTYPE_ARC,
    FUTYPE_BUTTON,
    FUTYPE_CANVAS,
    FUTYPE_CHOICE,
    FUTYPE_CHOICES,
    FUTYPE_COLORPICKER,
    FUTYPE_COLORSCHEME,
    FUTYPE_COPYAREA,
    FUTYPE_DRAWINFO,
    FUTYPE_DRAWSTUFF,
    FUTYPE_EVENT,
    FUTYPE_EXTENTS,
    FUTYPE_FUTER,
    FUTYPE_PROG,
    FUTYPE_GFXBUF,
    FUTYPE_GRID,
    FUTYPE_HITBOX,
    FUTYPE_IVACTION,
    FUTYPE_KEYMAP,
    FUTYPE_LABEL,
    FUTYPE_MENU,
    FUTYPE_MENUBAR,
    FUTYPE_MENUITEM,
    FUTYPE_OFFSET,
    FUTYPE_PALETTE,
    FUTYPE_PALETTE_ENTRY,
    FUTYPE_PLACEMENT,
    FUTYPE_POLYFILL,
    FUTYPE_POLYLINE,
    FUTYPE_POLYRECT,
    FUTYPE_POLYSEGMENT,
    FUTYPE_POSITION,
    FUTYPE_PRIMITIVELIST,
    FUTYPE_SCREEN,
    FUTYPE_SEGMENT,
    FUTYPE_SIMPLETEXT,
    FUTYPE_SIZE,
    FUTYPE_STATE,
    FUTYPE_STRING,
    FUTYPE_STYLE,
    FUTYPE_TRANSMOGRIFIER_CHAIN,
    FUTYPE_TRANSMOGRIFIER_ARGS,
    FUTYPE_TEXT,
    FUTYPE_THREAD,
    FUTYPE_WIDGET_CONFIG,
    FUTYPE_WINDOW,
} futer_type;

typedef enum futer_event_type {
    FUTER_E_BUTTON_PRESS,
    FUTER_E_BUTTON_RELEASE,
    FUTER_E_MENU_OPEN,
    FUTER_E_MENU_SELECT,
    /* these need to go */
    FUTER_E_REDRAW_REQUEST,
    FUTER_E_REFRESH_REQUEST,
    /* this one replaces them, it... provokes a reaction. */
    FUTER_E_PROVOCATION,
    FUTER_E_CANCEL,
    FUTER_E_OK,
    FUTER_E_TAB,
    FUTER_E_BACKTAB,
    FUTER_E_FOCUS,
    FUTER_E_UNFOCUS,
    FUTER_E_HOVER,
    FUTER_E_UNHOVER,
    FUTER_E_MAPPED,
    FUTER_E_UNMAPPED,
    FUTER_E_EXPOSED,
    FUTER_E_RESIZED,
    FUTER_E_KEYDOWN,
    FUTER_E_KEYUP,
    FUTER_E_STATE_CHANGE,
} futer_event_type;

#ifdef _FUTER_FUTYPE_MAPS

typedef struct futer_event_str_t {
    const futer_event_type type;
    const char *desc;
} futer_event_str_t;

typedef struct futer_type_str_t {
    const futer_type type;
    const char *desc;
} futer_type_str_t;

static const futer_event_str_t futer_event_str_map[] = {
    {FUTER_E_BACKTAB, "BackTab"},
    {FUTER_E_BUTTON_PRESS, "ButtonPress"},
    {FUTER_E_BUTTON_RELEASE, "ButtonRelease"},
    {FUTER_E_CANCEL, "Cancel"},
    {FUTER_E_EXPOSED, "Exposed"},
    {FUTER_E_FOCUS, "Focus"},
    {FUTER_E_HOVER, "Hover"},
    {FUTER_E_KEYDOWN, "KeyDown"},
    {FUTER_E_KEYUP, "KeyDown"},
    {FUTER_E_KEYUP, "StateChange"},
    {FUTER_E_MAPPED, "Mapped"},
    {FUTER_E_MENU_OPEN, "MenuOpen"},
    {FUTER_E_MENU_SELECT, "MenuSelect"},
    {FUTER_E_OK, "OK"},
    {FUTER_E_PROVOCATION, "Provocation"},
    {FUTER_E_REDRAW_REQUEST, "RedrawRequest"},
    {FUTER_E_REFRESH_REQUEST, "RefreshRequest"},
    {FUTER_E_RESIZED, "Resized"},
    {FUTER_E_TAB, "Tab"},
    {FUTER_E_UNFOCUS, "Unfocus"},
    {FUTER_E_UNHOVER, "Unhover"},
    {FUTER_E_UNMAPPED, "Unmapped"},
};

static const int futer_event_str_count =
    sizeof(futer_event_str_map) / sizeof(futer_event_str_t);

#define LAST_FUTER_EVENT_TYPE FUTER_E_RESIZED

static const futer_type_str_t futer_type_str_map[] = {
    {FUTYPE_NONE, "None"},
    {FUTYPE_ARC, "Arc"},
    {FUTYPE_BUTTON, "Button"},
    {FUTYPE_CANVAS, "Canvas"},
    {FUTYPE_CHOICE, "Choice"},
    {FUTYPE_CHOICES, "Choices"},
    {FUTYPE_COLORPICKER, "ColorPicker"},
    {FUTYPE_COLORSCHEME, "ColorScheme"},
    {FUTYPE_COPYAREA, "CopyArea"},
    {FUTYPE_DRAWINFO, "DrawInfo"},
    {FUTYPE_DRAWSTUFF, "DrawStuff"},
    {FUTYPE_EVENT, "Event"},
    {FUTYPE_EXTENTS, "Extents"},
    {FUTYPE_FUTER, "FUTER"},
    {FUTYPE_PROG, "Program"},
    {FUTYPE_GFXBUF, "GfxBuffer"},
    {FUTYPE_GRID, "Grid"},
    {FUTYPE_HITBOX, "Hitbox"},
    {FUTYPE_IVACTION, "1ntervalAction"},
    {FUTYPE_KEYMAP, "Keymap"},
    {FUTYPE_LABEL, "Label"},
    {FUTYPE_MENU, "Menu"},
    {FUTYPE_MENUBAR, "Menubar"},
    {FUTYPE_MENUITEM, "Menuitem"},
    {FUTYPE_OFFSET, "Offset"},
    {FUTYPE_PALETTE, "Palette"},
    {FUTYPE_PALETTE_ENTRY, "PaletteEntry"},
    {FUTYPE_PLACEMENT, "Placement"},
    {FUTYPE_POLYFILL, "Polyfill"},
    {FUTYPE_POLYLINE, "Polyline"},
    {FUTYPE_POLYRECT, "Polyrectp"},
    {FUTYPE_POLYSEGMENT, "Polysegment"},
    {FUTYPE_POSITION, "Position"},
    {FUTYPE_PRIMITIVELIST, "PrimitiveList"},
    {FUTYPE_SCREEN, "Screen"},
    {FUTYPE_SEGMENT, "Segment"},
    {FUTYPE_SIMPLETEXT, "SimpleText"},
    {FUTYPE_SIZE, "Size"},
    {FUTYPE_STATE, "State"},
    {FUTYPE_STRING, "String"},
    {FUTYPE_STYLE, "Style"},
    {FUTYPE_TRANSMOGRIFIER_CHAIN, "XmogrifierChain"},
    {FUTYPE_TRANSMOGRIFIER_ARGS, "XmogrifierArgs"},
    {FUTYPE_TEXT, "Text"},
    {FUTYPE_THREAD, "Thread"},
    {FUTYPE_WIDGET_CONFIG, "WidgetConfig"},
    {FUTYPE_WINDOW, "Window"},
};

static const int futer_type_str_count =
    sizeof(futer_type_str_map) / sizeof(futer_type_str_t);

#define LAST_FUTYPE FUTYPE_WINDOW

#endif /* _FUTER_FUTYPE_MAPS */



#define FUTYPE_PRIMITIVES \
    {FUTYPE_COPYAREA,     \
     FUTYPE_POLYFILL,     \
     FUTYPE_POLYLINE,     \
     FUTYPE_POLYRECT,     \
     FUTYPE_POLYSEGMENT,  \
     FUTYPE_SEGMENT,      \
     FUTYPE_ARC,          \
     FUTYPE_NONE}

#define FUTYPE_DRAWABLES    \
    {                       \
        FUTYPE_BUTTON,      \
        FUTYPE_CANVAS,      \
        FUTYPE_COLORPICKER, \
        FUTYPE_DRAWSTUFF,   \
        FUTYPE_GRID,        \
        FUTYPE_LABEL,       \
        FUTYPE_MENU,        \
        FUTYPE_MENUBAR,     \
        FUTYPE_MENUITEM,    \
        FUTYPE_SIMPLETEXT,  \
        FUTYPE_TEXT,        \
        FUTYPE_WINDOW,      \
        FUTYPE_NONE,        \
    }

#define FUTYPE_SURFACES \
    {                   \
        FUTYPE_WINDOW,  \
        FUTYPE_CANVAS,  \
    }

#define FU_TYPED futer_type futype

typedef struct futyped {
    FU_TYPED;
} futyped;

#define FU_IDENTIFIABLE \
    FU_TYPED;           \
    futid_t futid

typedef struct futer_generic {
    FU_IDENTIFIABLE;
} futer_generic_t;

typedef struct futer_binding futer_binding_t;
typedef struct futer_bindings futer_bindings_t;
typedef struct futer_choice futer_choice_t;
typedef struct futer_choices futer_choices_t;
typedef struct futer_color_scheme futer_color_scheme_t;
typedef struct futer_drawable futer_drawable_t;
typedef struct futer_drawable_vtable futer_drawable_vtable_t;
typedef struct futer_drawinfo futer_drawinfo_t;
typedef struct futer_event futer_event_t;
typedef struct futer_font_hershey futer_font_hershey_t;
typedef struct futer_gfxbuf futer_gfxbuf_t;
typedef struct futer_hitbox futer_hitbox_t;
typedef struct futer_placement futer_placement_t;
typedef struct futer_point futer_point;
typedef struct futer_position futer_position_t;
typedef struct futer_size futer_size_t;
typedef struct futer_state futer_state_t;
typedef struct futer_style futer_style_t;
typedef struct futer_surface_vtable futer_surface_vtable_t;
typedef struct futer_window futer_window_t;


/**
 * draw to xcb_drawable by default
 * use _drawinfo->xcb_drawable as scratchpad
 * surface copies xcb_drawable whenever it redraws
 *
 */

typedef struct futer_event futer_event_t;

#define FU_DRAWABLE                    \
    FU_IDENTIFIABLE;                   \
    futer_state_t *state;              \
    futer_style_t *style;              \
    futer_size_t *size;                \
    futer_position_t *position;        \
    futer_placement_t *placement;      \
    futer_drawable_t *surface;         \
    futer_gfxbuf_t *front;             \
    futer_gfxbuf_t *back;              \
    futer_drawinfo_t *_drawinfo;       \
    futer_drawable_traits_enum traits; \
    futer_scale_factor_t scale;        \
    uint32_t eventmask;                \
    pthread_mutex_t mutex;             \
    pthread_cond_t condvar;            \
    futer_drawable_vtable_t d;

#define FU_SURFACE            \
    futer_drawable_t **subs;  \
    uint16_t nsubs;           \
    uint16_t asubs;           \
    futer_surface_vtable_t s;

typedef struct futer_drawable_vtable {
    void (*set_size)(void *, futer_size_t *);
    void (*set_style)(void *, futer_style_t *);
    void (*set_scale)(void *, futer_scale_factor_t);
    void (*set_position)(void *, futer_position_t *);
    void (*set_placement)(void *, futer_placement_t *);
    futer_drawinfo_t *(*get_drawinfo)(void *);
    void (*update)(void *);
    void (*recalc)(void *);
    void (*redraw)(void *);
    void (*react)(void *);
    void (*process_event)(void *, futer_event_t *);
    void (*click)(void *, futer_event_t *e);
    void (*unclick)(void *, futer_event_t *e);
    void (*keydown)(void *, futer_event_t *e);
    void (*keyup)(void *, futer_event_t *e);
    void (*resized)(void *, futer_event_t *e);
    void (*provoke)(void *, void *origin);
} futer_drawable_vtable_t;

typedef struct futer_surface futer_surface_t;
typedef struct futer_surface_vtable {
    futer_surface_t *(*relayout)(void *);
    futer_surface_t *(*copy_sub)(void *, void *);
    futer_surface_t *(*add_sub)(void *, void *);
    futer_surface_t *(*draw_sub)(void *, void *);
    futer_surface_t *(*update)(void *);
    futer_surface_t *(*provoke_recursively)(void *, void *origin);
    futer_surface_t *(*recalc_recursively)(void *, void *origin);
} futer_surface_vtable_t;

typedef struct futer_drawable {
    FU_DRAWABLE;
} futer_drawable_t;

typedef struct futer_surface {
    FU_DRAWABLE;
    FU_SURFACE;
} futer_surface_t;

/**
 * attempts at dimensions.
 */
typedef struct futer_size {
    FU_TYPED;
    uint32_t width;
    uint32_t height;
    uint32_t eff_width;
    uint32_t eff_height;
} futer_size_t;

typedef struct futer_offset {
    FU_TYPED;
    int32_t xoff;
    int32_t yoff;
} futer_offset_t;

typedef struct futer_corner_position {
    futer_corner_t which;
    futer_coordinate_x_origin_enum x_origin;
    futer_coordinate_y_origin_enum y_origin;
} futer_corner_position_t;

typedef struct futer_position {
    FU_TYPED;
    int32_t x;
    int32_t y;

    int32_t eff_x;
    int32_t eff_y;
} futer_position_t;

typedef struct futer_placement {
    FU_TYPED;

    futer_coordinate_x_origin_enum x_origin;
    futer_coordinate_y_origin_enum y_origin;

    futer_placement_gravitational_h_enum horiz_placement;
    futer_placement_gravitational_v_enum vert_placement;

    futer_placement_mode_enum mode;

    futer_corner_position_t *corners[4];
} futer_placement_t;

/**
 * coordinates'n'stuff
 *
 * all primitives have a win and pen, ones with points have the
 * usual nitems/aitems method of keeping track of allocation,
 * rest are a mess
 */

#define FU_PRIMITIVE               \
    FU_TYPED;                      \
    futer_pen_t *pen;              \
    futer_rgb_t rgb;               \
    futer_line_width_t line_width;

typedef struct futer_primitive {
    FU_PRIMITIVE;
} futer_primitive;

#define FU_POINTS         \
    FU_PRIMITIVE;         \
    futer_point **points; \
    size_t npoints;       \
    size_t apoints;

#ifdef _FUTER_PIXEL_MACROS
#define futer_pixel_a(_pxp) (_pxp->octet[3])
#define futer_pixel_r(_pxp) (_pxp->octet[2])
#define futer_pixel_g(_pxp) (_pxp->octet[1])
#define futer_pixel_b(_pxp) (_pxp->octet[0])
#endif

typedef struct futer_pixel_t {
    futer_pixel_source_enum source;
    void *srcp;
    int error;
    union {
        uint32_t value;
        uint8_t octet[4];
    };
} futer_pixel_t;

typedef struct futer_points_primitive {
    FU_POINTS;
} futer_points_primitive;

typedef struct futer_point {
    int32_t x;
    int32_t y;
} futer_point;


typedef enum futer_lut_type_enum {
    FUTER_LUT_LIN,
    FUTER_LUT_LOG,
} futer_lut_type_enum;

typedef struct futer_uint8_lut_state {
    uint8_t factor;
    uint8_t values[0x100];
} futer_uint8_lut_state;

typedef struct futer_int16_lut_state {
    uint8_t factor;
    int16_t values[0x10000];
} futer_int16_lut_state;

typedef struct futer_int32_lut_state {
    uint8_t factor;
    int32_t **values;
} futer_int32_lut_state;

typedef struct futer_copyarea {
    FU_TYPED;
    futer_pen_t *pen;

    int32_t srcx;
    int32_t srcy;

    int32_t dstx;
    int32_t dsty;

    uint32_t width;
    uint32_t height;

    futer_gfxbuf_t *src;
} futer_copyarea_t;

typedef struct futer_polyline {
    FU_POINTS;
} futer_polyline_t;

typedef struct futer_polyfill {
    FU_POINTS;
} futer_polyfill_t;

typedef struct futer_rect {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
} futer_rect_t;

typedef struct futer_polyrect {
    FU_PRIMITIVE;
    futer_rect_t **rects;
    size_t nrects;
    size_t arects;
} futer_polyrect_t;

typedef struct futer_segment {
    int32_t x1, y1, x2, y2;
} futer_segment_t;

typedef struct futer_polysegment {
    FU_PRIMITIVE;
    futer_segment_t **segments;
    size_t nsegments;
    size_t asegments;
} futer_polysegment_t;

typedef struct futer_primitives {
    FU_TYPED;
    futer_primitive **primitives;
    size_t nprimitives;
    size_t aprimitives;
} futer_primitives_t;

typedef struct futer_string {
    FU_TYPED;
    char *bytes;
    size_t len;

    char **whitespace;
    size_t nwhitespace;
    size_t awhitespace;
    char **newlines;
    size_t nnewlines;
    size_t anewlines;
} futer_string_t;

typedef struct futer_extents {
    FU_TYPED;
    int32_t up;
    int32_t down;
    int32_t left;
    int32_t right;
    uint32_t width;
    uint32_t height;
    /* it is a certain sort of extent, too */
    size_t nsegments;
} futer_extents;


/**
 * system things such as events, threads etc
 */

typedef enum {
    FUTER_EVSYS_NONE,
    FUTER_EVSYS_INITIALIZED,
    FUTER_EVSYS_READY,
    FUTER_EVSYS_FULL
} futer_event_state_t;

typedef enum futer_thread_type_enum {
    FUTER_THREAD_MA1N        = 0,
    FUTER_THREAD_XC8MASTER   = 1,
    FUTER_THREAD_EVEN7RUNNER = (1 << 1),
    FUTER_THREAD_1NTERVAL    = (1 << 2),
    FUTER_THREAD_OTHER       = (1 << 15),
} futer_thread_type_enum;

typedef enum futer_thread_state_enum {
    FUTER_THREAD_STATE_NONE,
    FUTER_THREAD_STATE_STARTING,
    FUTER_THREAD_STATE_STARTED,
    FUTER_THREAD_STATE_FAILED,
} futer_thread_state_enum;

typedef struct futer_thread_t {
    FU_IDENTIFIABLE;
    futer_thread_type_enum type;
    futer_thread_state_enum state;
    futer_millis started;
    futyped *owner;
    pthread_t thread_id;
    char *name;
    const char *debug_prefix;
    sigset_t sigset;
} futer_thread_t;

typedef struct futer_tabindex_entry_t futer_tabindex_entry_t;

typedef struct futer_tabindex_entry_t {
    /* this drawable will become futer->focused */
    void *drawable;

    /* can be used for anything */
    void *state;

    futer_smallindex_t n;

    futer_tabindex_entry_t *next;
    futer_tabindex_entry_t *prev;
} futer_tabindex_entry_t;

typedef struct futer_tabindex_t {
    futer_tabindex_entry_t **entries;

    futer_smallindex_t nentries;
    futer_smallindex_t aentries;

    /* when user presses tab and nothing is in focus, this entry will
     * get focus. in case the programmer has given multiple entries
     * the lowest tabindex, the RNG shall decide which one wins.
     */
    futer_tabindex_entry_t *first;
} futer_tabindex_t;

typedef struct futer_interval_action {
    FU_IDENTIFIABLE;

    futer_smallindex_t id;

    futyped *owner;
    void *state;
    int (*action)(void *owner, void *state);

    futer_millis interval;
    futer_millis last_run;
    futer_millis next_run;

    futer_interval_action_flags_enum flags;

    TAILQ_ENTRY(futer_interval_action) actions;
} futer_interval_action_t;

typedef struct futer_palette_entry_t {
    futer_palette_index_t index;
    union {
        uint32_t rgb;
        uint8_t channels[4];
    };
#define FUTER_LINE_WEIGHTS 8
    futer_pen_t gc[FUTER_LINE_WEIGHTS];
} futer_palette_entry_t;

typedef struct futer_palette_t {
    FU_IDENTIFIABLE;

    futer_palette_entry_t **entries;
} futer_palette_t;

typedef struct futer_style {
    FU_IDENTIFIABLE;

    uint8_t button_border_width;
    uint8_t border_width;
    uint8_t padding;
    uint8_t margin;

    uint16_t em16ths[256];

    futer_font_hershey_t *font;

    futer_color_scheme_t *color_scheme;
} futer_style_t;

typedef struct futer_event {
    FU_TYPED;
    futer_event_type type;
    futer_millis when;
    futer_position_t *position;
    uint8_t code;
    void *target;
    void *origin;
    void *data;
    size_t datalen;
} futer_event_t;

typedef struct futer_hitbox {
    FU_IDENTIFIABLE;
    futer_drawable_t *owner;
    futer_size_t *size;
    futer_position_t *position;
    int16_t z;
} futer_hitbox_t;

/**
 * from here on, ID please.
 */

typedef struct futer_label {
    FU_DRAWABLE;
    futer_string_t *text;
    char *shortcut;
} futer_label;


typedef struct futer_drawinfo_cache_entry_t {
    uint64_t key;
    futer_drawinfo_t *drawinfo;
} futer_drawinfo_cache_entry_t;

typedef struct futer_drawinfo_cache_t {
    futer_drawinfo_cache_entry_t **entries;
    uint16_t nentries;
    uint16_t aentries;
} futer_drawinfo_cache_t;

typedef struct futer_drawinfo {
    FU_IDENTIFIABLE;

    futer_drawinfo_flag_enum flags;

    futer_errorstate_t error;

    futer_primitives_t *primitives;

    futer_position_t *position;
    futer_size_t *size;

    futer_rgb_t bg;
} futer_drawinfo_t;

typedef struct futer_color_scheme {
    FU_IDENTIFIABLE;

    /* futer_color_purpose_enum is index to this */
    futer_palette_entry_t **entries;
    uint8_t nentries;
    uint8_t aentries;
} futer_color_scheme_t;

typedef struct futer_keymap {
    FU_IDENTIFIABLE;

    uint16_t up;
    uint16_t down;
    uint16_t left;
    uint16_t right;
    uint16_t esc;
    uint16_t tab;
    uint16_t backspace;
    uint16_t enter;
} futer_keymap_t;

typedef struct futer_xcb_id {
    uint32_t xcb_id;
    void *owner;
    futer_xcb_id_usage_enum usage;
    char *(*str)(struct futer_xcb_id *);
    char *_str;
} futer_xcb_id_t;

typedef struct futer_xcb_id_usage_map_t {
    futer_xcb_id_t **ids;
    uint32_t nids;
    uint32_t aids;
} futer_xcb_id_usage_map_t;

typedef struct futer_state {
    FU_IDENTIFIABLE;
    futer_pointerstate_t pointer;
    futer_drawstate_t draw;
    futer_eventstate_t event;
    futer_errorstate_t error;
    futer_visibility_t visibility;
} futer_state_t;

typedef struct futer_binding {
    futer_drawable_t *drawable;
    void (*callback)(void *p, futer_binding_t *binding);

    uint8_t width;

    uint64_t n;

    uint64_t now;
    uint64_t prev;

    void *data;
    union {
        uint8_t *watch8;
        uint16_t *watch16;
        uint32_t *watch32;
        uint64_t *watch64;
    };
} futer_binding_t;

typedef struct futer_bindings {
    futer_binding_t **bindings;
    size_t nbindings;
    size_t abindings;
} futer_bindings_t;

typedef struct futer_choice {
    FU_TYPED;
    uint64_t value;
    futer_string_t *string;
} futer_choice_t;

typedef struct futer_choices {
    FU_TYPED;
    futer_choice_t **choices;
    size_t nchoices;
    size_t achoices;
} futer_choices_t;



inline static int __IS_FU_DRAWABLE(futyped *p) {
    const futer_type drawables[] = FUTYPE_DRAWABLES;
    const futer_type *ftp;

    if (!p) NOPE("expected a drawable fubject, got NULL");

    ftp = &drawables[0];

    while (ftp)
        if (*ftp == p->futype) return 1;
        else ftp++;

    return 0;
}

inline static int __IS_FU_PRIMITIVE(futyped *p) {
    const futer_type primitives[] = FUTYPE_PRIMITIVES;
    const int nprimitives = sizeof primitives / sizeof(futer_type);

    if (!p) NOPE("expected a primitive fubject, got NULL");

    for (int i = 0; i < nprimitives; i++)
        if (primitives[i] == p->futype) return 1;

    return 0;
}

inline static uint8_t _bpp_t_to_depth(futer_bpp_t bpp) {
    if (bpp == FUTER_BPP_32) return 32;
    if (bpp == FUTER_BPP_24) return 24;
    if (bpp == FUTER_BPP_16) return 16;
    if (bpp == FUTER_BPP_15) return 15;
    if (bpp == FUTER_BPP_8) return 8;
    if (bpp == FUTER_BPP_4) return 4;
    return 1;
}

inline static futer_bpp_t _depth_to_bpp_t(uint8_t depth) {
    if (depth == 32) return FUTER_BPP_32;
    if (depth == 24) return FUTER_BPP_24;
    if (depth == 16) return FUTER_BPP_16;
    if (depth == 15) return FUTER_BPP_15;
    if (depth == 8) return FUTER_BPP_8;
    if (depth == 4) return FUTER_BPP_4;
    return FUTER_BPP_1;
}
