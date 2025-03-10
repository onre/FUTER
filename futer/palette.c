#include "futer.h"
#include "fucros.h"
#include "os.h"
#include "event.h"
#include "font.h"
#include "xcb.h"

static void futer_palette_populate(futer_palette_t *palettep) {
    /* original: 0x00, 0x5f, 0x87, 0xaf, 0xd7, 0xff */
    const int rsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};
    const int gsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};
    const int bsteps[6] = {0x08, 0x3f, 0x77, 0xa0, 0xc8, 0xf0};

    futer_palette_entry_t *entryp;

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

            calloc_and_check(entryp, 1, sizeof(futer_palette_entry_t));

            memset(buf, 0, 6);
            memcpy(buf, line, 6);
            entryp->rgb            = strtol(buf, NULL, 16);
            entryp->index          = cnt;

            palettep->entries[cnt] = entryp;
            cnt++;
        }
    }
    free(line);
    free(buf);

    for (int r = 0; r < 6; r++)
        for (int g = 0; g < 6; g++)
            for (int b = 0; b < 6; b++) {
                calloc_and_check(entryp, 1,
                                 sizeof(futer_palette_entry_t));
                entryp->rgb =
                    (rsteps[r] << 16) + (gsteps[g] << 8) + bsteps[b];
                entryp->index = 16 + r * 36 + g * 6 + b;
                palettep->entries[16 + r * 36 + g * 6 + b] = entryp;
            }

    for (int i = 232; i < 256; i++) {
        calloc_and_check(entryp, 1, sizeof(futer_palette_entry_t));
        entryp->rgb = (((i - 231) * 0x0a) << 16)
                      + (((i - 231) * 0x0a) << 8) + ((i - 231) * 0x0a);
        entryp->index        = i;
        palettep->entries[i] = entryp;
    }
}

futer_palette_t *futer_palette_init(void) {
    futer_palette_t *palettep;

    calloc_and_check(palettep, 1, sizeof(futer_palette_t));
    calloc_and_check(palettep->entries, FUTER_PALETTE_COLOURS,
                     sizeof(futer_palette_entry_t *));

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
        debugprintf(D_HMM "creating pens for colour %08x\n",
                    entryp->rgb);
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
                                 futer_palette_index_t paletteindex) {
    if (paletteindex >= FUTER_PALETTE_COLOURS)
        return NULL;

    return futer_palette_check_gcs(palette->entries[paletteindex]);
}

#if 0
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
#endif
