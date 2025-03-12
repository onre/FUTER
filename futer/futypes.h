#pragma once

#include "os.h"
#include "funum.h"
#include "queue.h"

/**
 * all the simple typedefs should go here.
 */

typedef uint8_t futer_smallindex_t;
typedef uint16_t futer_mediumindex_t;
typedef uint32_t futer_largeindex_t;

typedef uint16_t futer_tabindex_order_t;
typedef uint32_t futid_t;

typedef xcb_gcontext_t futer_pen_t;

typedef uint16_t futer_palette_index_t;
typedef uint8_t futer_scale_factor;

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
    FUTYPE_FUTERPROG,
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
    {FUTER_E_BUTTON_PRESS, "ButtonPress"},
    {FUTER_E_BUTTON_RELEASE, "ButtonRelease"},
    {FUTER_E_MENU_OPEN, "MenuOpen"},
    {FUTER_E_MENU_SELECT, "MenuSelect"},
    {FUTER_E_REDRAW_REQUEST, "RedrawRequest"},
    {FUTER_E_REFRESH_REQUEST, "RefreshRequest"},
    {FUTER_E_CANCEL, "Cancel"},
    {FUTER_E_OK, "OK"},
    {FUTER_E_TAB, "Tab"},
    {FUTER_E_BACKTAB, "BackTab"},
    {FUTER_E_FOCUS, "Focus"},
    {FUTER_E_UNFOCUS, "Unfocus"},
    {FUTER_E_HOVER, "Hover"},
    {FUTER_E_UNHOVER, "Unhover"},
    {FUTER_E_MAPPED, "Mapped"},
    {FUTER_E_UNMAPPED, "Unmapped"},
    {FUTER_E_EXPOSED, "Exposed"},
    {FUTER_E_RESIZED, "Resized"},
    {FUTER_E_KEYDOWN, "KeyDown"},
    {FUTER_E_KEYUP, "KeyDown"},
    {FUTER_E_KEYUP, "StateChange"},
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
    {FUTYPE_FUTERPROG, "FUTERprogram"},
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
    {FUTYPE_TEXT, "Text"},
    {FUTYPE_THREAD, "Thread"},
    {FUTYPE_WIDGET_CONFIG, "WidgetConfig"},
    {FUTYPE_WINDOW, "Window"},
};

static const int futer_type_str_count =
    sizeof(futer_type_str_map) / sizeof(futer_type_str_t);

#define LAST_FUTYPE FUTYPE_WINDOW

#endif /* FUTYPE_MAPS */



#define FUTYPE_PRIMITIVES                                              \
    {FUTYPE_COPYAREA, FUTYPE_POLYFILL,    FUTYPE_POLYLINE,             \
     FUTYPE_POLYRECT, FUTYPE_POLYSEGMENT, FUTYPE_SEGMENT,              \
     FUTYPE_ARC,      FUTYPE_NONE}

#define FUTYPE_DRAWABLES                                               \
    {                                                                  \
        FUTYPE_BUTTON,     FUTYPE_CANVAS,  FUTYPE_COLORPICKER,         \
        FUTYPE_DRAWSTUFF,  FUTYPE_GRID,    FUTYPE_LABEL,               \
        FUTYPE_MENU,       FUTYPE_MENUBAR, FUTYPE_MENUITEM,            \
        FUTYPE_SIMPLETEXT, FUTYPE_TEXT,    FUTYPE_WINDOW,              \
        FUTYPE_NONE,                                                   \
    }

#define FUTYPE_SURFACES                                                \
    {                                                                  \
        FUTYPE_WINDOW,                                                 \
        FUTYPE_CANVAS,                                                 \
    }

#define FU_TYPED futer_type futype

typedef struct futyped {
    FU_TYPED;
} futyped;

#define FU_IDENTIFIABLE                                                \
    FU_TYPED;                                                          \
    futid_t futid

typedef struct futer_generic {
    FU_IDENTIFIABLE;
} futer_generic;

typedef struct futer_drawable_t futer_drawable_t;
typedef struct futer_drawinfo futer_drawinfo;
typedef struct futer_window futer_window;
typedef struct futer_state futer_state;
typedef struct futer_style futer_style;
typedef struct futer_size_t futer_size_t;
typedef struct futer_position_t futer_position_t;
typedef struct futer_placement_t futer_placement_t;
typedef struct futer_point futer_point;
typedef struct futer_hitbox futer_hitbox;

/**
 * draw to xcb_drawable by default
 * use _drawinfo->xcb_drawable as scratchpad
 * surface copies xcb_drawable whenever it redraws
 *
 */

typedef struct futer_event futer_event;

#define FU_DRAWABLE                                                    \
    FU_IDENTIFIABLE;                                                   \
    futer_state *state;                                                \
    futer_style *style;                                                \
    futer_size_t *size;                                                \
    futer_position_t *position;                                        \
    futer_placement_t *placement;                                      \
    futer_drawable_t *surface;                                         \
    xcb_drawable_t frontbuf;                                           \
    xcb_drawable_t backbuf;                                            \
    futer_drawinfo *_drawinfo;                                         \
    futer_drawable_traits_enum traits;                                 \
    futer_scale_factor scale;                                          \
    uint32_t eventmask;                                                \
    pthread_mutex_t mutex;                                             \
    pthread_cond_t condvar;                                            \
    void (*set_size)(void *, futer_size_t *);                          \
    void (*set_style)(void *, futer_style *);                          \
    void (*set_position)(void *, futer_position_t *);                  \
    void (*set_placement)(void *, futer_placement_t *);                \
    void (*update)(void *);                                            \
    void (*refresh)(void *); /* LEGACY */                              \
    void (*recalc)(void *);                                            \
    void (*redraw)(void *);                                            \
    void (*react)(void *);                                             \
    void (*process_event)(void *, futer_event *);                      \
    void (*click)(void *, futer_event *e);                             \
    void (*unclick)(void *, futer_event *e);                           \
    void (*keydown)(void *, futer_event *e);                           \
    void (*keyup)(void *, futer_event *e);

#define FU_SURFACE                                                     \
    futer_drawable_t **subs;                                           \
    uint16_t nsubs;                                                    \
    uint16_t asubs;                                                    \
    void (*relayout)(void *);                                          \
    void (*copy_sub)(void *, void *);                                  \
    void (*add_sub)(void *, void *);                                   \
    void (*draw_sub)(void *, void *);


typedef struct futer_drawable_t {
    FU_DRAWABLE;
} futer_drawable_t;

typedef struct futer_surface_t {
    FU_DRAWABLE;
    FU_SURFACE;
} futer_surface_t;

/**
 * coordinates'n'stuff
 *
 * all primitives have a win and pen, ones with points have the
 * usual nitems/aitems method of keeping track of allocation,
 * rest are a mess
 */

#define FU_PRIMITIVE                                                   \
    FU_TYPED;                                                          \
    futer_pen_t *pen

typedef struct futer_primitive {
    FU_PRIMITIVE;
} futer_primitive;

#define FU_POINTS                                                      \
    FU_PRIMITIVE;                                                      \
    futer_point **points;                                              \
    size_t npoints;                                                    \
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
    int16_t x;
    int16_t y;
} futer_point;

typedef struct futer_copyarea {
    FU_TYPED;
    int16_t srcx;
    int16_t srcy;

    uint16_t width;
    uint16_t height;

    xcb_gcontext_t *pen;
    xcb_drawable_t src;
} futer_copyarea;

typedef struct futer_polyline {
    FU_POINTS;
} futer_polyline;

typedef struct futer_polyfill {
    FU_POINTS;
} futer_polyfill;

typedef struct futer_rect {
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
} futer_rect;

typedef struct futer_polyrect {
    FU_PRIMITIVE;
    futer_rect **rects;
    size_t nrects;
    size_t arects;
} futer_polyrect;

typedef struct futer_segment {
    int16_t x1, y1, x2, y2;
} futer_segment;

typedef struct futer_polysegment {
    FU_PRIMITIVE;
    futer_segment **segments;
    size_t nsegments;
    size_t asegments;
} futer_polysegment;

typedef struct futer_primitives {
    FU_TYPED;
    futer_primitive **primitives;
    size_t nprimitives;
    size_t aprimitives;
} futer_primitives;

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
} futer_string;

typedef struct futer_extents {
    FU_TYPED;
    int16_t up;
    int16_t down;
    int16_t left;
    int16_t right;
    uint16_t width;
    uint16_t height;
} futer_extents;

/**
 * a text block defines font size, margins and the like.
 *
 * there are pointers to locations where text attributes change. by
 * default all blocks start with no attributes set.
 *
 */


typedef enum futer_text_coordinate_attrs_enum {
    FUTER_TEXT_COORD_ORIGIN_XY_TOP_LEFT,
    FUTER_TEXT_COORD_ORIGIN_Y_1ST_LINE_BASELINE,
    FUTER_TEXT_COORD_ORIGIN_CENTER,
} futer_text_coordinate_attrs_enum;

typedef enum futer_text_attrs_enum {
    FUTER_TEXT_NONE,
    FUTER_TEXT_BOLD       = 1,
    FUTER_TEXT_ITALIC     = (1 << 1),
    FUTER_TEXT_UNDERLINE  = (1 << 2),
    FUTER_TEXT_STRIKETHRU = (1 << 3),
    FUTER_TEXT_INVERSE    = (1 << 4),
    FUTER_TEXT_BLINK      = (1 << 5),
    FUTER_TEXT_EMPHASIS   = (1 << 6),
} futer_text_attrs_enum;

typedef enum futer_text_block_style_enum {
    FUTER_TEXT_STYLE_NONE,
    FUTER_TEXT_STYLE_PARAGRAPH,
    FUTER_TEXT_STYLE_HEADING,
    FUTER_TEXT_STYLE_QUOTE,
    FUTER_TEXT_STYLE_BLOCKQUOTE,
    FUTER_TEXT_STYLE_FIXED_WIDTH,
    FUTER_TEXT_STYLE_LIST_ORDERED,
    FUTER_TEXT_STYLE_LIST_UNORDERED,
} futer_text_block_style_enum;

typedef struct futer_text_attr_t {
    futer_text_attrs_enum attrs;
    uint32_t index;
} futer_text_attr_t;

typedef struct futer_text_block_attr_t {
    uint8_t size; /* in em-16th's, 0x40 being the norm */
    futer_text_attr_t **attrs;
    uint32_t nattrs;
    uint32_t aattrs;
    futer_text_block_style_enum style;
} futer_text_block_attr_t;

typedef struct futer_text_block_t {
    futer_string *content;
    futer_text_block_style_enum style;
} futer_text_block_t;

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
