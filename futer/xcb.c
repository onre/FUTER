#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "xcb.h"

#define FUTER_INITIAL_XIDS 8192

static futer_xcb_id_usage_map_t *futer_xcb_id_usage_map;

uint32_t futer_get_xcb_id(void *owner, futer_xcb_id_usage_enum usage) {
    futer_xcb_id_t *fxip;
    uint32_t ret;

    if (!futer_xcb_id_usage_map) {
        calloc_and_check(futer_xcb_id_usage_map, 1,
                         sizeof(futer_xcb_id_usage_map_t));
        calloc_and_check(futer_xcb_id_usage_map->ids,
                         FUTER_INITIAL_XIDS, sizeof(futer_xcb_id_t *));
        futer_xcb_id_usage_map->aids = FUTER_INITIAL_XIDS;
    }

    if (futer_xcb_id_usage_map->nids == futer_xcb_id_usage_map->aids)
        reallocarray_and_check(
            futer_xcb_id_usage_map->ids,
            (futer_xcb_id_usage_map->aids += FUTER_INITIAL_XIDS),
            sizeof(futer_xcb_id_t *));

    ret = xcb_generate_id(futer->screen->xcb_conn);

    calloc_and_check(fxip, 1, sizeof(futer_xcb_id_t));

    fxip->xcb_id                                              = ret;
    fxip->owner                                               = owner;
    fxip->usage                                               = usage;

    futer_xcb_id_usage_map->ids[futer_xcb_id_usage_map->nids] = fxip;
    futer_xcb_id_usage_map->nids++;

    INCSTAT(xcbids);

    return ret;
}

futer_xcb_id_t *futer_get_xcb_id_owner(uint32_t xcb_id) {
    for (int i = 0; i < futer_xcb_id_usage_map->nids; i++)
        if (futer_xcb_id_usage_map->ids[i]->xcb_id == xcb_id)
            return futer_xcb_id_usage_map->ids[i];

    return NULL;
}

static void futer_palette_populate(futer_palette_t *palettep) {
    /* original: 0x00, 0x5f, 0x87, 0xaf, 0xd7, 0xff */
    const int rsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};
    const int gsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};
    const int bsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};

    FILE *fp;
    char *line, *buf;
    size_t len;
    int cnt;

    calloc_and_check(buf, 8, 1);

    line = NULL;
    cnt  = 0;
    fp   = fopen(FUTER_DIR "/data/colors.txt", "r");

    if (!fp) {
        eprintf(
            "-- can't open the ANSI X3.64 RGB palette colour list: ");
        perror(FUTER_DIR "/data/ansi-colours.txt");
        futer_quit(1);
    }

    while (getline(&line, &len, fp) != -1) {
        if ((line[0] > 0x2f && line[0] < 0x3a)
            || (line[0] > 0x40 && line[0] < 0x47)
            || (line[0] > 0x60 && line[0] < 0x67)) {

            memset(buf, 0, 6);
            memcpy(buf, line, 6);
            palettep->rgb[cnt] = strtol(buf, NULL, 16);
            cnt++;
        }
    }
    free(line);
    free(buf);

    for (int r = 0; r < 6; r++)
        for (int g = 0; g < 6; g++)
            for (int b = 0; b < 6; b++)
                palettep->rgb[16 + r * 36 + g * 6 + b] =
                    (rsteps[r] << 16) + (gsteps[g] << 8) + bsteps[b];

    for (int i = 232; i < 256; i++)
        palettep->rgb[i] = (((i - 231) * 0x0a) << 16)
                           + (((i - 231) * 0x0a) << 8)
                           + ((i - 231) * 0x0a);
}

static futer_palette_t *futer_palette_init(void) {
    futer_palette_t *palettep;

    calloc_and_check(palettep, 1, sizeof(futer_palette_t));

    ONE_OF_FUTYPE(palettep, FUTYPE_PALETTE);

    futer_palette_populate(palettep);

    return palettep;
}

futer_palette_entry_t *
futer_palette_check_gcs(futer_palette_entry_t *entryp) {
    uint32_t mask;
    uint32_t values[2];

    if (!entryp)
        return NULL;

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;

    if (!entryp->gc[0]) {
        for (int i = 0; i < FUTER_LINE_WEIGHTS; i++) {
            entryp->gc[i] = futer_get_xcb_id(entryp, FUTER_XI_PEN_GC);

            values[0]     = entryp->rgb;
            values[1]     = i;

            xcb_create_gc(futer->screen->xcb_conn, entryp->gc[i],
                          futer->screen->xcb_screen->root, mask,
                          values);
        }
    }

    return entryp;
}

futer_palette_entry_t *
futer_palette_get_entry_by_index(const futer_palette_t *palette,
                                 uint16_t paletteindex) {
    if (paletteindex >= FUTER_PALETTE_COLOURS)
        return NULL;
    else
        return futer_palette_check_gcs(
            (futer_palette_entry_t *) &palette->entries[paletteindex]);
}

void futer_palette_gc_init(futer_palette_t *palette,
                           futer_window *fwp) {
    uint32_t mask;
    uint32_t values[2];

    FUCHECK(fwp, FUTYPE_WINDOW);

    mask = XCB_GC_FOREGROUND | XCB_GC_LINE_WIDTH;

    for (int colour = 0; colour < FUTER_PALETTE_COLOURS; colour++) {
        palette->entries[colour].rgb   = palette->rgb[colour];
        palette->entries[colour].index = colour;
        for (int weight = 0; weight < FUTER_LINE_WEIGHTS; weight++) {
            futer_pen_t pen;

            pen = futer_get_xcb_id(palette, FUTER_XI_PEN_GC);

            palette->entries[colour].gc[weight] = pen;
            palette->pen(colour, weight)        = pen; /* LEGACY */

            values[0]                           = palette->rgb[colour];
            values[1]                           = weight;

            xcb_create_gc(futer->screen->xcb_conn,
                          palette->pen(colour, weight), fwp->xcb_window,
                          mask, values);
        }
    }
}

static void futer_copyarea_gc_init(void) {
    uint32_t mask;
    uint32_t values[4];

    futer->screen->copyarea_gc =
        futer_get_xcb_id(futer, FUTER_XI_COPYAREA_GC);

    mask = XCB_GC_FOREGROUND | XCB_GC_BACKGROUND
           | XCB_GC_GRAPHICS_EXPOSURES;

    values[0] = futer->screen->palette->rgb[15];
    values[1] = futer->screen->palette->rgb[0];
    values[2] = 0;

    xcb_create_gc(futer->screen->xcb_conn, futer->screen->copyarea_gc,
                  futer->screen->xcb_screen->root, mask, values);
}

void futer_xcb_init(void) {
    xcb_screen_iterator_t iter;
    int *screen_number;

    calloc_and_check(screen_number, 1, sizeof(int));

    *screen_number = 0;

    calloc_and_check(futer->screen, 1, sizeof(futer_screen));


    futer->screen->xcb_conn = xcb_connect(NULL, screen_number);

    futer_xcbevent_init();

    iter = xcb_setup_roots_iterator(
        xcb_get_setup(futer->screen->xcb_conn));

    for (; iter.rem; --(*screen_number), xcb_screen_next(&iter))
        if (*screen_number == 0) {
            futer->screen->xcb_screen = iter.data;
            break;
        }

    free(screen_number);

    if (!futer->screen->xcb_screen)
        NOPE("iterator can not find a screen");

    futer->screen->width  = futer->screen->xcb_screen->width_in_pixels;
    futer->screen->height = futer->screen->xcb_screen->height_in_pixels;
    futer->screen->root_depth = futer->screen->xcb_screen->root_depth;

    calloc_and_check(futer->screen->windows, FUTER_INITIAL_WINDOWS,
                     sizeof(futer_window *));
    futer->screen->awindows = FUTER_INITIAL_WINDOWS;

    futer->screen->palette  = futer_palette_init();

    debugprintf(D_MISC "screen %d: %d x %d pixels, %d bpp\n",
                futer->screen->xcb_screen->root, futer->screen->width,
                futer->screen->height, futer->screen->root_depth);

    futer_copyarea_gc_init();
}

futer_window *futer_get_window_by_xcb_id(xcb_window_t wid) {
    for (int i = 0; i < futer->screen->nwindows; i++)
        if (futer->screen->windows[i]
            && futer->screen->windows[i]->xcb_window == wid)
            return futer->screen->windows[i];

    return NULL;
}

void futer_send_event_to_window_by_xcb_id(xcb_window_t xcb_id,
                                          futer_drawstate_t drawstate,
                                          futer_event_type evtype,
                                          void *data) {
    futer_window *fwp;
    futer_event *fep;

    fwp = futer_get_window_by_xcb_id(xcb_id);

    if (!fwp) {
        debugprintf(D_X "unknown window %d\n", xcb_id);
        return;
    }

    if (drawstate) {
        if (fwp->state->draw & drawstate) {
            debugprintf(
                D_DRAW
                "not sending an event for already-pending state\n");
            return;
        }
        fwp->state->draw |= drawstate;
    }
    fep = futer_event_new(evtype);
    FUCHECK(fep, FUTYPE_EVENT);
    fep->target = (futer_drawable_t *) fwp;
    if (data)
        fep->data = data;
    /* futer_event_add(fep, futer); */
    fwp->process_event(fwp, fep);
}

futer_pixel_t *
futer_get_pixel_from_xcb_drawable(xcb_drawable_t xcb_drawable,
                                  futer_pixel_source_enum source,
                                  int16_t x, int16_t y) {
    futer_pixel_t *pixelp;
    xcb_image_t *xcb_image;

    calloc_and_check(pixelp, 1, sizeof(futer_pixel_t));

    xcb_image = xcb_image_get(futer->screen->xcb_conn, xcb_drawable, x,
                              y, 1, 1, FUTER_XCB_PLANE_MASK_ALL,
                              XCB_IMAGE_FORMAT_Z_PIXMAP);

    if (!xcb_image) {
        pixelp->error = 1;
    } else {
        pixelp->source = source;
        pixelp->value  = xcb_image_get_pixel(xcb_image, 0, 0);

        xcb_image_destroy(xcb_image);
    }
    return pixelp;
}
