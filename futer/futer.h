#pragma once

#include <xcb/xcb.h>
#include <xcb/xproto.h>
#include <xcb/xcb_errors.h>

#include "debug.h"
#include "os.h"

#include "smallstamps.h"
#include "funum.h"
#include "futypes.h"
#include "futypemacros.h"
#include "fugeo.h"
#include "hershey.h"
#include "thread.h"

#define FUTER_DEFAULT_FONT_INDEX                16
#define FUTER_INITIAL_CHILDREN                  16
#define FUTER_INITIAL_BINDINGS                  16
#define FUTER_INITIAL_WINDOWS                   8
#define FUTER_INITIAL_CHOICES                   8
#define FUTER_INITIAL_ANYTHING                  8
#define FUTER_STRING_MAX                        1024

#define FUTER_PALETTE_COLOURS                   256
#define FUTER_LINE_WEIGHTS                      8

#define FUTER_DRAWING_STATS                     1

#define FUTER_BASE_SCALE                        0x40
#define FUTER_BASE_FACTOR                       FUTER_BASE_SCALE
#define FUTER_BASE_SCALE_FACTOR                 FUTER_BASE_FACTOR

#define FUTER_OTHER_SCALE                       8

#define FUTER_DIR                               "./futer"

#define FUTER_HZ                                60
#define FUTER_TICK_MS                           (1000 / FUTER_HZ)

#define FUTER_EVSYS_Q_LEN                       1024

#define FUTER_LINE_THIN                         1
#define FUTER_LINE_MEDIUM                       2
#define FUTER_LINE_THICK                        4

#define FUTER_XCB_POINTS                        1024
#define FUTER_XCB_RECTANGLES                    1024
#define FUTER_XCB_SEGMENTS                      1024

#define FUTER_DEFAULT_STYLE_BUTTON_BORDER_WIDTH 4
#define FUTER_DEFAULT_STYLE_BORDER_WIDTH        2
#define FUTER_DEFAULT_STYLE_MARGIN              8
#define FUTER_DEFAULT_STYLE_PADDING             4

#define FUTER_THREAD_NAME_MA1N                  "main"
#define FUTER_THREAD_NAME_XC8MASTER             "XC8master"
#define FUTER_THREAD_NAME_EVEN7RUNNER           "even7runner"
#define FUTER_THREAD_NAME_1NTERVAL              "1nterval"
#define FUTER_THREAD_NAME_OTHER                 "other"

#ifdef DEBUG
#define FUTER_THREAD_START_TIMEOUT 120   /* seconds */
#else
#define FUTER_THREAD_START_TIMEOUT 1     /* seconds */
#endif

#define FUTER_EGA_BLACK         0x0      /* 0x0 */
#define FUTER_EGA_BLUE          0xaa     /* 0x1 */
#define FUTER_EGA_GREEN         0xaa00   /* 0x2 */
#define FUTER_EGA_CYAN          0xaaaa   /* 0x3 */
#define FUTER_EGA_RED           0xaa0000 /* 0x4 */
#define FUTER_EGA_PURPLE        0xaa00aa /* 0x5 */
#define FUTER_EGA_BROWN         0xaa5500 /* 0x7 */
#define FUTER_EGA_LTGRAY        0xaaaaaa /* 0x6 */
#define FUTER_EGA_GRAY          0x555555 /* 0x8 */
#define FUTER_EGA_LTBLUE        0x5555ff /* 0x9 */
#define FUTER_EGA_LTGREEN       0x55ff55 /* 0xa */
#define FUTER_EGA_LTCYAN        0x55ffff /* 0xb */
#define FUTER_EGA_PINK          0xff5555 /* 0xc */
#define FUTER_EGA_MAGENTA       0xff55ff /* 0xd */
#define FUTER_EGA_YELLOW        0xffff55 /* 0xe */
#define FUTER_EGA_WHITE         0xffffff /* 0xf */

#define FUTER_PIXEL_ERROR       0xffffdeaf

#define FUTER_INITIAL_DRAWABLES 16

typedef struct futer_drawinfo_cache_entry_t {
    uint64_t key;
    futer_drawinfo *drawinfo;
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

    futer_primitives *primitives;

    futer_position_t *position;
    futer_size_t *size;
} futer_drawinfo;

typedef struct futer_palette_entry_t {
    uint8_t index;
    union {
        uint32_t rgb;
        uint8_t channels[4];
    };

    futer_pen_t gc[FUTER_LINE_WEIGHTS];
} futer_palette_entry_t;

typedef struct futer_palette_t {
    FU_IDENTIFIABLE;

    futer_palette_entry_t **entries;
} futer_palette_t;

typedef struct futer_color_scheme_t {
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
} futer_keymap;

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
} futer_state;

#define EMNOMINATOR 16

#define EM16THS(_integer, _fraction)                                   \
    ((_integer & 0xf) << 4) + (_fraction & 0xf)
#define EM16IFY(_struct, _memb) ((_struct)->em16ths[(_struct)->_memb])

#define D_EM16THS(_fdp, _integer, _fraction)                           \
    (_fdp)->style->em16ths[((_integer & 0xf) << 4) + (_fraction & 0xf)]

#define EMS(_integer, _fraction)                                       \
    (futer->style->em16ths[((_integer & 0xf) << 4) + (_fraction & 0xf)])

#define _ftemindex(_integer, _fraction)                                \
    ((_integer & 0xf) << 4) + (_fraction & 0xf)
#define _ftems(_integer, _fraction, _x)                                \
    (_x)->em16ths[_ftemindex(_integer, _fraction)]


typedef struct futer_style {
    FU_IDENTIFIABLE;

    uint8_t button_border_width;
    uint8_t border_width;
    uint8_t padding;
    uint8_t margin;

    uint16_t em16ths[256];

    futer_font_hershey_t *font;

    futer_color_scheme_t *color_scheme;
} futer_style;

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
} futer_event;

typedef struct futer_hitbox {
    FU_IDENTIFIABLE;
    futer_drawable_t *owner;
    futer_size_t *size;
    futer_position_t *position;
    int16_t z;
} futer_hitbox;

/**
 * from here on, ID please.
 */

typedef struct futer_label {
    FU_DRAWABLE;
    futer_string *text;
    char *shortcut;
} futer_label;

typedef struct futer_drawable_simpletext_t {
    FU_DRAWABLE;
    futer_string *string;
    void (*set_string)(void *, futer_string *);
    futer_font_hershey_t *font;
    futer_pen_t *pen;

    futer_extents *extents;
} futer_drawable_simpletext_t;

typedef struct futer_text futer_text;
typedef struct futer_text {
    FU_DRAWABLE;
    void (*set_align)(void *, futer_align_enum);
    void (*set_valign)(void *, futer_valign_enum);
    void (*set_string)(void *, futer_string *);

    xcb_drawable_t scratchpad;


    futer_string *string;


    futer_string **substrings;
    uint16_t nsubstrings;
    uint16_t asubstrings;

    char **lbreaks;
    uint16_t nlbreaks;
    uint16_t albreaks;

    futer_align_enum align;
    futer_valign_enum valign;

    futer_extents *extents;
} futer_text;

typedef struct futer_button {
    FU_DRAWABLE;
    futer_label *label;

    xcb_drawable_t scratchpad;
} futer_button;

typedef struct futer_canvas futer_canvas;
typedef struct futer_canvas {
    FU_DRAWABLE;
    FU_SURFACE;

    futer_size_t *canvas_size;

    int16_t canvas_x;
    int16_t canvas_y;

    int16_t origin_x;
    int16_t origin_y;

    int16_t prev_x;
    int16_t prev_y;

    xcb_drawable_t canvasbuf;

    uint8_t following;

    futer_interval_action_t *follower;

    void (*set_canvas_size)(futer_canvas *, futer_size_t *);
} futer_canvas;

typedef enum futer_grid_options {
    FUTER_GRIDOPT_NONE,
    FUTER_GRIDOPT_HILIT_AXIS        = 1,
    FUTER_GRIDOPT_DRAW_SUBDIVISIONS = (1 << 1),
} futer_grid_options;

typedef struct futer_grid {
    FU_DRAWABLE;

    uint32_t grid_x_len;
    uint32_t grid_y_len;

    uint32_t grid_x_lines;
    uint32_t grid_y_lines;

    uint8_t subdivisions;

    uint8_t zoom;
    uint8_t initialzoom;
    int8_t zoomstep;

    /* current grid position */
    int32_t grid_x;
    int32_t grid_y;

    uint16_t xstep;
    uint16_t ystep;

    futer_grid_options grid_options;

    futer_pen_t *gridpen;
    futer_pen_t *subdivpen;
    futer_pen_t *highlightpen;

    futer_drawinfo *grid_drawinfo;
    futer_drawinfo *drawpad_drawinfo;

    /* futer_drawinfo_cache_t *gridcache; */

    xcb_drawable_t gridpad;
    xcb_drawable_t gridpads[0x100];

    xcb_drawable_t drawpad;
    xcb_drawable_t drawpadmask;
    xcb_gcontext_t drawpadcopypen;

    void (*zoom_plus)(void *);
    void (*zoom_minus)(void *);
    void (*zoom_initial)(void *);
} futer_grid;

typedef struct futer_drawstuff {
    FU_DRAWABLE;

} futer_drawstuff;

typedef struct futer_colorpicker {
    FU_DRAWABLE;
    uint32_t color;
    uint32_t current_color;
    uint32_t index;
} futer_colorpicker;

typedef struct futer_menu {
    FU_DRAWABLE;
    futer_string *title;
    struct futer_menu_item **contents;
} futer_menu;

typedef struct futer_menu_bar {
    FU_DRAWABLE;
    futer_menu **menus;
} futer_menu_bar;

typedef struct futer_menu_item {
    FU_DRAWABLE;
    union {
        struct futer_menu submenu;
        futer_label *label;
    };
    void (*doit)(futer_generic *);
} futer_menu_item;

typedef struct futer_window futer_window;
typedef struct futer_screen {
    FU_TYPED;

    xcb_connection_t *xcb_conn;
    xcb_screen_t *xcb_screen;
    xcb_errors_context_t *xcb_errctx;
    uint16_t width;
    uint16_t height;
    uint8_t root_depth;
    futer_window **windows;
    uint16_t nwindows;
    uint16_t awindows;
    futer_palette_t *palette;
    xcb_pixmap_t *stipple;

    xcb_gcontext_t copyarea_gc;

} futer_screen;

typedef struct futer_window {
    FU_DRAWABLE;
    FU_SURFACE;

    uint16_t nchildren;
    uint16_t achildren;
    futer_drawable_t **children;

    futer_string *title;

    futer_window_state_enum wstate;
    void (*map_callback)(void *, futer_event *);
    void (*first_map_callback)(void *, futer_event *);
    void (*unmap_callback)(void *, futer_event *);
    futer_screen *screen;
    futer_palette_t *palette;
    xcb_window_t xcb_window;

    futer_hitbox **hitboxes;
    size_t nhitboxes;
    size_t ahitboxes;
} futer_window;

typedef struct futer_widget_config {
    FU_TYPED;
    futer_style *style;
    futer_label *label;
    futer_font_hershey_t *font;
    uint16_t tab_index;
} futer_widget_config;

typedef struct futer_binding_t futer_binding_t;
typedef struct futer_binding_t {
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

typedef struct futer_bindings_t {
    futer_binding_t **bindings;
    size_t nbindings;
    size_t abindings;
} futer_bindings_t;

typedef struct futer_choice_t {
    FU_TYPED;
    uint64_t value;
    futer_string *string;
} futer_choice_t;

typedef struct futer_choices_t {
    FU_TYPED;
    futer_choice_t **choices;
    size_t nchoices;
    size_t achoices;
} futer_choices_t;

typedef struct futer_prog_t {
    FU_IDENTIFIABLE;
    futer_string *name;
    int argc;
    char **argv;

    void *state;

} futer_prog_t;

#define FUTER_GET_LCP(_var)                                            \
    do {                                                               \
        pthread_mutex_lock(&futer->mutex.lcp);                         \
        _var = futer->lcp;                                             \
        pthread_mutex_unlock(&futer->mutex.lcp);                       \
    } while (0)

#define FUTER_SET_LCP(_val)                                            \
    do {                                                               \
        pthread_mutex_lock(&futer->mutex.lcp);                         \
        futer->lcp = _val;                                             \
        pthread_cond_broadcast(&futer->condvar.lcp_changed);           \
        pthread_mutex_unlock(&futer->mutex.lcp);                       \
    } while (0)

#define FUTER_MOUSE1 (1 << 8)
#define FUTER_MOUSE2 (1 << 9)
#define FUTER_MOUSE3 (1 << 10)
#define FUTER_MOUSE4 (1 << 11)
#define FUTER_MOUSE5 (1 << 12)

/**
 * FUTER - the only of its kind
 *
 */
typedef struct futer_t {
    FU_IDENTIFIABLE;
    uint32_t next_free_futid;

    futer_prog_t *prog;
    futer_bindings_t *bindings;
    futer_screen *screen;
    futer_drawable_t *pressed;
    futer_drawable_t *focused;

    int16_t pointer_x;
    int16_t pointer_y;
    uint16_t pointer_state;

    futer_style *style;
    futer_color_scheme_t *color_scheme;

    futer_event **event_q, **event_q_w, **event_q_r, **event_q_head,
        **event_q_tail;
    size_t event_q_len;
    futer_event_state_t event_system_state;

    futer_position_t *zero_position;
    futer_placement_t *default_placement;

    futer_thread_t **threads;
    uint8_t nthreads;
    uint8_t athreads;

    futer_thread_type_enum systhreads;

    /* this is used to sync things when starting up and shutting down*/
    futer_lifecycle_phase_enum lcp;

    struct {
        /* futer_event_add, futer_event_get */
        pthread_mutex_t event_q;
        /* id gen */
        pthread_mutex_t futid_create;
        /* most of thread management functions */
        pthread_mutex_t thread_mgmt;
        /* thread start */
        pthread_mutex_t thread_start;
        /* enable/disable timer tick */
        pthread_mutex_t interval_state;
        /* modify interval actions list */
        pthread_mutex_t interval_actions;
        /* statistics */
        pthread_mutex_t stats;
        /* drawing statistics */
        pthread_mutex_t drawstats;
        /* "lifecycle phase" :----D */
        pthread_mutex_t lcp;
        /* for operating on the related condvar */
        pthread_mutex_t events_pending;
    } mutex;

    struct {
        /**
	 * the thread-starting thread (ma1n) does not continue
	 * execution until the started thread clears this one.
	 *
	 * TODO: timeout. this should be cleared right after init.
	 */
        pthread_cond_t thread_started;
        /**
	 * this fires when there's work to do for even7runner.
	 */
        pthread_cond_t events_pending;
        /**
	 * whenever the prog enters a new stage in its journey from
	 * dust to dust.
	 */
        pthread_cond_t lcp_changed;
    } condvar;

    time_t started;

    struct {
        uint64_t events; /* internal ones */
        uint64_t xcbevents;
        uint64_t xcbids;
        uint64_t ticks;  /* times the interval routine has ran */
        uint64_t threads;
        uint16_t luts;
        uint64_t cached_luts;
        uint64_t dichits;
        uint64_t dicmisses;
        uint64_t ivactions;
        uint64_t eventrunnerwakeups;
    } stats;

    struct {
        uint64_t polylines;
        uint64_t polylinepoints;
        uint64_t polyfills;
        uint64_t polyfillpoints;
        uint64_t polyrectangles;
        uint64_t rectangles;
        uint64_t polysegments;
        uint64_t segments;
        uint64_t copyareas;
    } drawstats;

    sigset_t sigset;
} futer_t;

#define INCSTAT(__stat)                                                \
    do {                                                               \
        pthread_mutex_lock(&futer->mutex.stats);                       \
        futer->stats.__stat++;                                         \
        pthread_mutex_unlock(&futer->mutex.stats);                     \
    } while (0)

#if FUTER_DRAWING_STATS
#define INCDRAWSTAT(__stat)                                            \
    do {                                                               \
        pthread_mutex_lock(&futer->mutex.drawstats);                   \
        futer->drawstats.__stat++;                                     \
        pthread_mutex_unlock(&futer->mutex.drawstats);                 \
    } while (0)
#else
#define INCDRAWSTAT(__state)
#endif

extern futer_t *futer;

/** return mod N fraction of an uint16_t value.
 * @param uint16_t numerator 
 * @param uint16_t denominator
 * @param uint16_t modulo optional
 * @param uint16_t val 
 * @return the result.
 */
static inline uint16_t futer_fraction(uint16_t numerator,
                                      uint16_t denominator,
                                      uint16_t modulo, uint16_t val) {
    return (val * numerator) / denominator
           - (((val * numerator) / denominator)
              % (modulo ? modulo : 1));
}

#define _ffrac(__n, __d, __v) futer_fraction(__n, __d, __v)


/**
 * futer.c
 */

uint32_t futid_create(void);

void futer_panic(char *);
/* sleep until something happens. */
void futer_is_now(void);
void futer_deinit(void);

futer_screen *futer_get_screen(void);

futer_state *futer_state_new(void);
futer_point *futer_point_new(int16_t x, int16_t y);
futer_size_t *futer_size_new(uint16_t width, uint16_t height);
futer_offset *futer_offset_new(int16_t xoff, int16_t off);
futer_position_t *futer_position_copy(futer_position_t *srcfpp);
futer_position_t *futer_position_new(int16_t x, int16_t y);

futer_placement_t *futer_placement_new(
    futer_placement_mode_enum mode,
    futer_coordinate_x_origin_enum x_origin,
    futer_coordinate_y_origin_enum y_origin,
    futer_placement_gravitational_h_enum horiz_placement,
    futer_placement_gravitational_v_enum vert_placement);
futer_color_scheme_t *futer_get_default_color_scheme(void);

void futer_set_default_style(futer_style *);
futer_style *futer_get_default_style(void);
futer_label *futer_get_default_label(void);

#define FUTER_COPY_AREA_USE_ABS_XY 0
#define FUTER_COPY_AREA_USE_EFF_XY 1

void futer_copy_area(xcb_drawable_t dst, xcb_drawable_t src,
                     futer_position_t *dstpos, futer_position_t *srcpos,
                     futer_size_t *sizep, int use_dst_eff_xy,
                     int use_src_eff_xy);

futer_pen_t *futer_gimme_pen(futer_color_purpose_enum, void *);
uint32_t futer_gimme_rgb(futer_color_purpose_enum, void *);
futer_window *futer_find_window(void *p);
futer_position_t *futer_position_relative_to(void *p, void *p2);


/**
 * draw all on a predetermined surface
 */
void futer_draw(futer_drawable_t **fdpp, size_t n);
/**
 * draw all n items in fdpp to xcb_drawable
 */
void futer_draw_on_xcb_drawable(futer_drawable_t **fdpp, size_t n,
                                xcb_drawable_t xcb_drawable);

void futer_draw_print_stats(void);
/**
 * draw p on xcb_drawable at position pp
 */
void futer_draw_one_on_xcb_drawable(void *p,
                                    xcb_drawable_t xcb_drawable,
                                    futer_position_t *pp);

/* make futer aware of the window */
void futer_add_window(futer_window *fwp);

void futer_recalc_all_windows(void);
void futer_draw_all_windows(void);

futer_hitbox *futer_hitbox_new(futer_drawable_t *fdp, futer_size_t *fsp,
                               futer_position_t *fpp, int16_t z);

void futer_set_pressed(void *p);
void futer_set_focused(void *p);
futer_drawable_t *futer_unset_pressed(void);

void futer_quit(int retval);

futer_style *futer_style_new(futer_style *copy_from);
void futer_style_copy_values(futer_style *dst, futer_style *src);
void futer_style_calculate_em16ths(futer_style *dst, uint8_t scale);
void futer_drawable_set_font(futer_drawable_t *fdp,
                             futer_font_hershey_t *font);
/* area copy operation from src to dst */
futer_copyarea *futer_copyarea_new(int16_t srcx, int16_t srcy,
                                   uint16_t width, uint16_t height,
                                   xcb_drawable_t src);

xcb_pixmap_t futer_create_pixmap(uint16_t width, uint16_t height);
void futer_destroy_pixmap(xcb_pixmap_t pixmap_id);

/**
 * error.c
 */
int futer_check_xcb_error(void);
void futer_handle_xcb_error(xcb_generic_error_t *error);

/**
 * button.c
 */
futer_button *futer_button_create(futer_widget_config *confp);
void futer_button_set_label(void *p, futer_string *title);
void futer_button_set_position(void *p, futer_position_t *fpp);
void futer_button_set_size(void *p, futer_size_t *fsp);
void futer_button_recalc(void *p);

/**
 * text.c 
 */
futer_text *futer_text_create(char *str);
void futer_text_set_string(void *p, futer_string *fsp);
void futer_text_add_lbreak(void *p, char *brk);
void futer_text_recalc(void *p);
void futer_text_set_align(void *p, futer_align_enum align);
void futer_text_set_valign(void *p, futer_valign_enum valign);
void futer_text_set_style(void *p, futer_style *fsp);

/**
 * window.c
 */
futer_window *futer_window_create(futer_size_t *fszp,
                                  futer_position_t *fpp);
futer_window *futer_window_create_proportional(uint16_t width,
                                               uint16_t height,
                                               uint8_t size);
futer_window *futer_window_xcb_create(futer_window *fwp);
futer_window *futer_window_map(futer_window *fwp);
futer_window *futer_window_unmap(futer_window *fwp);
futer_window *futer_window_add_child(futer_window *fwp, void *child);
void futer_window_update_hitbox(futer_window *fwp, void *p);
futer_window *futer_window_set_title(futer_window *fwp,
                                     futer_string *title);
void futer_window_clear(futer_window *fwp);
void futer_window_resize(futer_window *fwp);
void futer_window_resize_to(futer_window *fwp, uint16_t width,
                            uint16_t height);
void futer_window_recalc(void *);
void futer_window_refresh(void *);
futer_hitbox *futer_window_get_hitbox(futer_window *fwp,
                                      futer_drawable_t *fdp);
void futer_window_process_event(void *p, futer_event *fep);
void futer_window_draw(void *p);
void futer_window_update(void *p);
void futer_window_relayout(void *p);
void futer_window_map_callback(void *p, futer_event *fep);
void futer_window_clear_rect(futer_window *fwp, int16_t x, int16_t y,
                             uint16_t width, uint16_t height);


/**
 * print.c
 */
void futer_print_futyped(futyped *fp);

/**
 * poly.c
 */
futer_polyline *futer_polyline_new(size_t npoints);
futer_polyfill *futer_polyfill_new(size_t npoints);
futer_polyrect *futer_polyrect_new(size_t nrects);
futer_polysegment *futer_polysegment_new(size_t nsegments);


void futer_move_polylines(futer_polyline **plp, futer_offset *off,
                          size_t n);
void futer_scale_polylines(futer_polyline **plp, uint8_t factor,
                           size_t n);

void futer_polyline_add_point(futer_polyline *plp, int16_t x,
                              int16_t y);
void futer_polyfill_add_point(futer_polyfill *pfp, int16_t x,
                              int16_t y);
void futer_polylines_join(futer_polyline **dst, futer_polyline **src);
futer_polyline **futer_polylines_copy(futer_polyline **src, size_t n);
futer_rect *futer_rect_new(int16_t x, int16_t y, uint16_t width,
                           uint16_t height);
void futer_polyrect_add_new_rect(futer_polyrect *prp, int16_t x,
                                 int16_t y, uint16_t width,
                                 uint16_t height);
futer_segment *futer_segment_new(uint16_t x1, uint16_t y1, uint16_t x2,
                                 uint16_t y2);
void futer_polysegment_add_new_segment(futer_polysegment *fpsgp,
                                       uint16_t x1, uint16_t y1,
                                       uint16_t x2, uint16_t y2);
/**
 * string.c
 */

futer_string *futer_string_new(char *);
futer_string *futer_string_copy(futer_string *);
futer_string *futer_string_substring(futer_string *, uint16_t,
                                     uint16_t);
futer_string *futer_string_substring_p(futer_string *, char *, char *);
void futer_string_destroy(futer_string *);
void futer_string_analyze(futer_string *);
futer_string *futer_string_new_asprintf(const char *fmt, ...);

/**
 * primitives.c
 */

futer_primitives *futer_primitives_new(size_t n);
void futer_primitives_add(futer_primitives *fprip, futer_primitive *fp);
void futer_primitives_clear(futer_primitives *fprip);
void futer_primitives_destroy(futer_primitives *fprip);

/**
 * interval.c
 */

void futer_interval_handler(int signum);
void futer_interval_init(void);
void *futer_interval_thread_run(void *);
futer_interval_state_t
futer_interval_state_set(futer_interval_state_t state);
void futer_interval_state_reset(futer_interval_state_t state);
futer_interval_action_t *futer_interval_action_add(
    void *owner, void *state, int (*action)(void *owner, void *state),
    futer_millis interval, futer_interval_action_flags_enum flags);
void futer_interval_action_delete(futer_interval_action_t *actionp);
void futer_interval_iterate_actions(void);

/**
 * binding.c
 */
void futer_binding_init(void);
void futer_binding_interval_handler(int signum);
void futer_binding_add(void *p, void *watch, uint8_t width,
                       void (*callback)(void *p, futer_binding_t *bip),
                       void *data);
/**
 * choices.c
 */

futer_choices_t *futer_choices_new(size_t nchoices);
futer_choices_t *
futer_choices_from_callback(futer_choice_t *(*callback)(void *context),
                            void *context);
futer_choice_t *futer_choice_new(uint64_t value, futer_string *string);
/**
 * drawable.c
 */
void futer_drawable_init(void *p, void (*refresh)(void *),
                         void (*recalc)(void *),
                         void (*redraw)(void *));
void futer_drawable_draw(void *p);
void futer_drawable_react(void *p);
void futer_drawable_provoke(void *p);
void futer_drawable_refresh(void *p);
void futer_drawable_set_position(void *p, futer_position_t *positionp);
void futer_drawable_set_placement(void *p,
                                  futer_placement_t *placementp);
void futer_drawable_set_size(void *p, futer_size_t *sizep);
void futer_drawable_set_style(void *p, futer_style *stylep);
void futer_drawable_set_pen(void *p, uint8_t index, futer_pen_t *pen);
void futer_drawable_resized(void *p);
void futer_drawable_resize_to(void *p, uint16_t width, uint16_t height);
void futer_drawable_check(void *p);
void futer_drawable_request_refresh(void *p);
void futer_drawable_request_redraw(void *p);
void futer_drawable_process_event(void *p, futer_event *fep);
void futer_drawable_add_frame(void *sp, void *p);
futer_extents *futer_drawable_print(void *p, int16_t x, int16_t y,
                                    futer_scale_factor scale,
                                    futer_string *fsp);
futer_extents *futer_drawable_asprintf(void *p, int16_t x, int16_t y,
                                       futer_scale_factor scale,
                                       const char *fmt, ...);
xcb_drawable_t futer_drawable_create_scratchpad(void *p, uint16_t width,
                                                uint16_t height);
xcb_drawable_t futer_drawable_create_mask(void *p, uint16_t width,
                                          uint16_t height);
void futer_drawable_destroy_scratchpad(xcb_drawable_t scratchpad);

void futer_drawable_back_to_front(void *p);
void futer_drawable_draw_sub(void *p, void *s);
void futer_drawable_allocate_buffers(void *p);
void futer_drawable_update(void *p);

/**
 * canvas.c
 */
void futer_canvas_add_child(futer_canvas *fcp, void *p);
void futer_canvas_recalc(void *p);
void futer_canvas_set_canvas_size(futer_canvas *fcp,
                                  futer_size_t *fszp);
futer_canvas *futer_canvas_create(futer_size_t *fszp,
                                  futer_position_t *fpp);
void futer_canvas_click(void *p, futer_event *fep);
void futer_canvas_unclick(void *p, futer_event *fep);

/**
 * grid.c
 */
futer_grid *futer_grid_create(uint32_t grid_x_len, uint32_t grid_y_len,
                              uint32_t h_lines, uint32_t v_lines,
                              uint8_t subdivisions,
                              uint32_t initial_zoom,
                              futer_grid_options grid_options);
void futer_grid_draw(void *p);
void futer_grid_recalc(void *p);

void futer_grid_clear(futer_grid *gridp);
void futer_grid_draw_on_grid(futer_grid *gridp,
                             futer_primitives *primp);
void futer_grid_click(void *p, futer_event *fep);
void futer_grid_keydown(void *p, futer_event *fep);
void futer_grid_keyup(void *p, futer_event *fep);
void futer_grid_zoom_plus(void *p);
void futer_grid_zoom_minus(void *p);
void futer_grid_zoom_initial(void *p);


/**
 * drawstuff.c
 */
futer_drawstuff *futer_drawstuff_new(futer_size_t *,
                                     futer_position_t *);
void futer_drawstuff_draw(void *p);
void futer_drawstuff_recalc(void *p);
void futer_drawstuff_add_primitive(futer_drawstuff *drawstuffp,
                                   futer_primitive *fp);
void futer_drawstuff_clear(futer_drawstuff *drawstuffp);

/**
 * xcbevent.c
 */
void futer_xcbevent_init(void);
void *futer_xcbevent_thread_run(void *);
void futer_handle_pending_xcb_events(void);

/**
 * init.c
 */
void futer_init(char *progname);

/**
 * colorpicker.c
 */
futer_colorpicker *futer_colorpicker_create(uint32_t color);
void futer_colorpicker_recalc(void *p);
void futer_colorpicker_click(void *p, futer_event *fep);
futer_pixel_t *
futer_get_pixel_from_xcb_drawable(xcb_drawable_t xcb_drawable,
                                  futer_pixel_source_enum source,
                                  int16_t x, int16_t y);
/**
 * signal.c
 */
void futer_signal_init(void);

/**
 * layout.c
 */
void futer_layout_drawables(void *pp, int nthings, uint16_t w,
                            uint16_t h);
void futer_layout_drawables_on_drawable(void *p, void *pp, int nthings);

/**
 * simpletext.c
 */
void futer_drawable_simpletext_recalc(void *p);
futer_drawable_simpletext_t *
futer_drawable_simpletext_create(char *str, futer_pen_t *pen,
                                 futer_font_hershey_t *font);
void futer_drawable_simpletext_set_string(void *p, futer_string *fsp);

/**
 * surface.c
 */
void futer_surface_init(void *p);
void futer_surface_clear_sub_rect(void *p, void *s);
void futer_surface_copy_sub(void *p, void *s);
void futer_surface_add_sub(void *p, void *s);
void futer_surface_update(void *p);
void futer_surface_relayout(void *p);
void futer_surface_provoke_recursively(void *p);

/** colorscheme.c
 * 
 */
void futer_color_scheme_init(void);
futer_color_scheme_t *futer_create_default_color_scheme(void);
futer_color_scheme_t *futer_color_scheme_new(void);
futer_color_scheme_t *futer_color_scheme_copy(futer_color_scheme_t *);
void futer_color_scheme_add(futer_color_scheme_t *schemep,
                            futer_color_purpose_enum purp,
                            futer_palette_index_t paletteindex);
/**
 * palette.c
 */
futer_palette_entry_t *
futer_palette_get_entry_by_index(const futer_palette_t *palette,
                                 futer_palette_index_t paletteindex);
void futer_palette_gc_init(futer_palette_t *palette, futer_window *fwp);
futer_palette_t *futer_palette_init(void);
futer_palette_entry_t *
futer_palette_check_gcs(futer_palette_entry_t *entryp);
xcb_gcontext_t *
futer_gimme_palette_pen(futer_palette_index_t paletteindex);
uint32_t futer_gimme_palette_rgb(futer_palette_index_t paletteindex);

/**
 * smallstamps.c
 */
futer_millis millis(void);
futer_micros micros(void);
futer_nanos nanos(void);

/**
 * xcb.c
 */
int futer_flush(void);
int futer_sync(void);
