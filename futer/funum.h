#pragma once


typedef enum futer_pointerstate_t {
    FUTER_S_NONE,
    FUTER_S_PRESSED,
    FUTER_S_HOVERED,
    FUTER_S_FOCUSED,
} futer_pointerstate_t;

typedef enum futer_drawstate_t {
    /* the drawable is fine.
     */
    FUTER_S_ALL_GOOD      = 0,

    /* the drawable must redraw itself prior to any buffer copying. the redraw
     * operation should suffice for UI state changes such as button press/release
     * etc.
     */
    FUTER_S_MUST_REDRAW   = 1,

    /* the drawable must recalculate its contents because of various reasons and
     * won't be copied prior to this being done.
     */
    FUTER_S_MUST_RECALC   = (1 << 1),

    /* the drawable must update its contents by, say, reprinting the displayed
     * string as its value has changed.
     */
    FUTER_S_MUST_UPDATE   = (1 << 2),

    /* the drawable has completed the redraw operation and the frontbuf should
     * be copied to the surface.
     */
    FUTER_S_REDRAWN       = (1 << 3),

    /* the drawable has been resized. can be cleared once bufs etc are of right
     * size.
     */
    FUTER_S_RESIZED       = (1 << 4),

    /* the drawable needs to be laid out prior to any buffer operations.
     */
    FUTER_S_MUST_RELAYOUT = (1 << 5),
    FUTER_S_MUST_RESIZE   = (1 << 6),
} futer_drawstate_t;

typedef enum futer_eventstate_t {
    /* the drawable is willing to accept events.
     */
    FUTER_S_NORMAL_EVENTSTATE,

    /* the drawable requests all events directed to itself to be dropped.
     */
    FUTER_S_DROP_EVENTS,
} futer_eventstate_t;

typedef enum futer_errorstate_t {
    FUTER_S_NO_ERROR             = 0,
    FUTER_S_SIZE_MISSING         = 1,
    FUTER_S_STYLE_MISSING        = (1 << 1),
    FUTER_S_POSITION_MISSING     = (1 << 2),
    FUTER_S_PLACEMENT_MISSING    = (1 << 3),
    FUTER_S_XCB_DRAWABLE_MISSING = (1 << 4),
    FUTER_S_DRAWINFO_CORRUPTED   = (1 << 5),
    FUTER_S_DRAWINFO_PEN_MISSING = (1 << 6),
    FUTER_S_DRAWINFO_RGB_MISSING = (1 << 7),
    FUTER_S_COPYAREA_SRC_MISSING = (1 << 8),
    FUTER_S_DRAWINFO_MISSING     = (1 << 9),
    FUTER_S_UNKNOWN_PRIMITIVE    = (1 << 10),
} futer_errorstate_t;

typedef enum futer_visibility_t {
    FUTER_V_HIDDEN,
    FUTER_V_VISIBLE,
    FUTER_V_INVISIBLE,
} futer_visibility_t;

typedef enum futer_drawinfo_flag_enum {
    FUTER_DRAWINFO_NO_FLAGS         = 0,

    /* clear the destination buffer before drawing
     */

    FUTER_DRAWINFO_CLEAR            = 1,

    /* legacy? */
    FUTER_DRAWINFO_NO_BACK_BUFFER   = (1 << 1),

    /* makes futer_draw_one_on_xcb_drawable()
     * use effective coords as the base offset
     * instead of absolute ones. used by drawables
     * which want to draw on themselves.
     */
    FUTER_DRAWINFO_USE_EFFECTIVE_XY = (1 << 2),

    /* copy from back to surface instead of front.
     * handy for things like buttons with two state
     * graphics - both can be predrawn and then just
     * change this back and forth as required.
     */
    FUTER_DRAWINFO_USE_BACKBUF      = (1 << 3),
} futer_drawinfo_flag_enum;

typedef enum futer_coordinate_x_origin_enum {
    FUTER_X_ORIGIN_LEFT,
    FUTER_X_ORIGIN_RIGHT,
    FUTER_X_ORIGIN_PARENT
} futer_coordinate_x_origin_enum;

typedef enum futer_coordinate_y_origin_enum {
    FUTER_Y_ORIGIN_TOP,
    FUTER_Y_ORIGIN_BOTTOM,
    FUTER_Y_ORIGIN_PARENT
} futer_coordinate_y_origin_enum;

typedef enum futer_placement_gravitational_h_enum {
    FUTER_POS_H_ABS,
    FUTER_POS_H_LEFT,
    FUTER_POS_H_CENTER,
    FUTER_POS_H_RIGHT,
} futer_placement_gravitational_h_enum;

typedef enum futer_placement_gravitational_v_enum {
    FUTER_POS_V_ABS,
    FUTER_POS_V_TOP,
    FUTER_POS_V_CENTER,
    FUTER_POS_V_BOTTOM,
} futer_placement_gravitational_v_enum;

typedef enum futer_align_enum {
    FUTER_ALIGN_LEFT,
    FUTER_ALIGN_CENTER,
    FUTER_ALIGN_RIGHT,
} futer_align_enum;

typedef enum futer_valign_enum {
    FUTER_VALIGN_TOP,
    FUTER_VALIGN_CENTER,
    FUTER_VALIGN_BOTTOM,
} futer_valign_enum;

typedef enum futer_corner_t {
    FUTER_CORNER_TOP_LEFT,
    FUTER_CORNER_TOP_RIGHT,
    FUTER_CORNER_BOTTOM_RIGHT,
    FUTER_CORNER_BOTTOM_LEFT,
} futer_corner_t;

typedef enum futer_placement_mode_enum {
    FUTER_PLACEMENT_ABSOLUTE,
    FUTER_PLACEMENT_GRAVITATIONAL,
    FUTER_PLACEMENT_CORNER,
} futer_placement_mode_enum;

typedef enum futer_colorname_enum {
    FUTER_BLACK,
    FUTER_MAROON,
    FUTER_GREEN,
    FUTER_BROWN,
    FUTER_BLUE,
    FUTER_PURPLE,
    FUTER_CYAN,
    FUTER_GRAY,
    FUTER_LTGRAY,
    FUTER_RED,
    FUTER_LTGREEN,
    FUTER_YELLOW,
    FUTER_LTBLUE,
    FUTER_MAGENTA,
    FUTER_LTCYAN,
    FUTER_WHITE,
} futer_colorname_enum;

/*
 * UPDATE THIS DEFINE WHEN ADDING COLOR PURPOSES
 */
#define FUTER_NCOLPURPS 9
typedef enum futer_color_purpose_enum {
    FUTER_COLPURP_BG,
    FUTER_COLPURP_FG,
    FUTER_COLPURP_EMPHASIS,
    FUTER_COLPURP_TOPLEFT,
    FUTER_COLPURP_BOTTOMRIGHT,
    FUTER_COLPURP_TEXTBG,
    FUTER_COLPURP_TEXTFG,
    FUTER_COLPURP_SUCCESS,
    FUTER_COLPURP_FAILURE,
} futer_color_purpose_enum;

typedef enum futer_xcb_id_usage_enum {
    FUTER_XI_OTHER,
    FUTER_XI_PEN_GC,
    FUTER_XI_COPYAREA_GC,
    FUTER_XI_WINDOW,
    FUTER_XI_PIXMAP,
    FUTER_XI_FRONTBUF,
    FUTER_XI_BACKBUF,
    FUTER_XI_SCRATCHPAD,
    FUTER_XI_MASK,
    FUTER_XI_CLEAR_GC,
} futer_xcb_id_usage_enum;

typedef enum futer_window_state_enum {
    FUTER_W_WITHOUT_FORM_AND_VOID = 0,
    FUTER_W_INITIALIZED           = 1,
    FUTER_W_XCB_CREATED           = (1 << 2),
    FUTER_W_MAPPED                = (1 << 3),
    FUTER_W_ICONIFIED             = (1 << 4),
    FUTER_W_NEVER_MAPPED          = (1 << 5),
} futer_window_state_enum;

/* check for FUTER_GS_DYING on thread wakeup and if we are dying, wrap
 * things up.
 */
typedef enum futer_lifecycle_phase_enum {
    FUTER_LCP_NONE,
    FUTER_LCP_INITIALIZING,
    FUTER_LCP_XCB_CONNECTED,
    FUTER_LCP_READY,
    FUTER_LCP_XCB_DISCONNECTED,
    FUTER_LCP_DYING,
} futer_lifecycle_phase_enum;

typedef enum futer_interval_state_t {

    /* futer_interval_init() has not been called and
     * submitted events will be silently dropped.
     */
    FUTER_INTERVAL_UNINITIALIZED,

    /* initialized and ready to run */
    FUTER_INTERVAL_INITIALIZED,

    /* running */
    FUTER_INTERVAL_RUNNING,

    /* externally paused */
    FUTER_INTERVAL_PAUSED,
} futer_interval_state_t;

/* wtf? */
typedef enum futer_pixel_source_enum {
    FUTER_PIXEL_SOURCE_NONE,
    FUTER_PIXEL_SOURCE_XCB_DRAWABLE,
    FUTER_PIXEL_SOURCE_XCB_DRAWINFO_DRAWABLE,
    FUTER_PIXEL_SOURCE_XCB_WINDOW,
} futer_pixel_source_enum;

typedef enum futer_drawable_traits_enum {
    FUTER_TRAIT_NONE         = 0,

    /* wants to be able to receive mouse events */
    FUTER_TRAIT_WANT_HITBOX  = 1,

    /* wants a frame around itself */
    FUTER_TRAIT_WANT_FRAME   = (1 << 1),

    /* can add subdrawables and use futer_surface_* methods*/
    FUTER_TRAIT_SURFACE      = (1 << 2),

    /* allocate backbuf too */
    FUTER_TRAIT_WANT_BACKBUF = (1 << 3),

    /* this gives the drawable a 1bpp clip/plane mask */
    FUTER_TRAIT_WANT_MASK    = (1 << 4),

    /* use TEXTFG/BG instead of FG/BG */
    FUTER_TRAIT_DISPLAY_TEXT = (1 << 5),
} futer_drawable_traits_enum;

typedef enum futer_interval_action_flags_enum {
    FUTER_IVA_NONE    = 0,
    FUTER_IVA_ONESHOT = 1,
} futer_interval_action_flags_enum;

typedef enum futer_bpp_enum {
    FUTER_BPP_1,
    FUTER_BPP_4,
    FUTER_BPP_8,
    FUTER_BPP_15,
    FUTER_BPP_16,
    FUTER_BPP_24,
    FUTER_BPP_32,
} futer_bpp_enum_t;

typedef enum futer_border_type {
    FUTER_BORDER_TYPE_NONE,
    FUTER_BORDER_TYPE_SUNKEN,
    FUTER_BORDER_TYPE_RAISED,
    FUTER_BORDER_TYPE_RAISED_EXP,
} futer_border_type_t;
