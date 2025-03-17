#include "futer.h"
#include "fucros.h"
#include "hershey.h"
#include "hershey_maps.h"
#include "hershey_index.h"
#include "hershey_unicode_map.h"
#include "hershey_classes.h"
#include "font.h"
#include "os.h"

static futer_fontdata_hershey_t *occidental;
static futer_font_hershey_subclass_t **subclasses;
static futer_font_hershey_t **fonts;
static uint8_t nsubclasses, nfonts;

futer_font_hershey_glyph_t *futer_font_hershey_space         = NULL;
futer_font_hershey_glyph_t *futer_font_hershey_end_of_string = NULL;
futer_font_hershey_glyph_t *futer_font_hershey_newline       = NULL;
futer_font_hershey_glyph_t *futer_font_hershey_unmapped      = NULL;

/* offsets 10-29 are always the same */
const unicode_hershey_map_t hershey_punctuation_map[]        = {
    {'.', 1210},
    {',', 1211},
    {':', 1212},
    {';', 1213},
    {'!', 1214},
    {'?', 1215},
    {'\'', 1216},
    {'*', 1219},
    {'(', 1221},
    {')', 1222},
    {'[', 1223},
    {']', 1224},
    {'{', 1225},
    {'}', 1226},
};

const unicode_hershey_map_t hershey_special_map[] = {
    {'.', 1210}, {',', 1211},  {':', 1212}, {';', 1213}, {'!', 1214},
    {'?', 1215}, {'\'', 1216}, {'*', 1219}, {'(', 1221}, {')', 1222},
    {'[', 1223}, {']', 1224},  {'{', 1225}, {'}', 1226}, {'-', 1231},
    {'+', 1232}, {'=', 1238},  {'<', 1241}, {'>', 1242}, {'%', 1271},
    {'&', 1272}, {'@', 1273},  {'$', 1274}, {0}
};

/**
 * all coords relative to ascii R. R itself = pen up.
 */

static futer_font_hershey_glyph_t *
hershey_process_line(char *line, int len) {
    futer_font_hershey_glyph_t *glyfp;
    futer_font_glyph_meta_t *fontmetap;
    char *temp_ptr, *line_ptr;
    int32_t max_y, min_y, x, y, prev_x, prev_y, skip;
    uint8_t n_vertices;

    if (len < 10) {
        debugprintf(D_FONT "ignoring line with less than 10 chars\n");
        return NULL;
    }

    line_ptr = line;

    calloc_and_check(glyfp, 1, sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(fontmetap, 1, sizeof(futer_font_glyph_meta_t));

    glyfp->meta = fontmetap;

    calloc_and_check(temp_ptr, 1, 6);

    memcpy(temp_ptr, line_ptr, 5);
    glyfp->index = atoi(temp_ptr);

    memset(temp_ptr, 0, 6);
    line_ptr += 5;

    memcpy(temp_ptr, line_ptr, 3);
    n_vertices = atoi(temp_ptr) - 1;
    line_ptr += 3;

    free(temp_ptr);

    glyfp->left = *line_ptr - 'R';
    line_ptr++;

    glyfp->right = *line_ptr - 'R';
    line_ptr++;

    fontmetap->segments = futer_polysegment_new(1);

    temp_ptr            = line_ptr;

    prev_x              = 0;
    prev_y              = 0;
    x                   = 0;
    y                   = 0;
    max_y               = 0;
    min_y               = 0;
    skip                = 1;

    /* turn hershey segments into a single futer polysegment */
    for (int i = 0; i < n_vertices; i++) {
        x = *temp_ptr - 'R';
        temp_ptr++;
        y = *temp_ptr - 'R';
        temp_ptr++;

        if (!(x == -50 && y == 0) && !skip) {
            futer_polysegment_add_segment(
                fontmetap->segments, prev_x, prev_y, x, y
            );
            if (y > max_y) max_y = y;
            if (y < min_y) min_y = y;
            prev_x = x;
            prev_y = y;
        } else if (x == -50 && y == 0) skip = 1;
        else {
            if (y > max_y) max_y = y;
            if (y < min_y) min_y = y;
            prev_x = x;
            prev_y = y;
            skip   = 0;
        }
    }

    glyfp->extent_width  = glyfp->right - glyfp->left;
    glyfp->extent_height = max_y - min_y;

    glyfp->down          = max_y;
    glyfp->up            = min_y;

    /* if we can assign a nice description to the glyph, that's
     * exactly the thing we're going to do.
     */
    for (int i = 0; i < HERSHEY_INDEX_ITEMS; i++)
        if (hershey_index[i].index == glyfp->index)
            glyfp->meta->desc = strdup(hershey_index[i].desc);

    return glyfp;
}

futer_font_hershey_glyph_t *
futer_font_hershey_glyph_get_by_index(uint16_t index) {
    if (index < occidental->nglyphs) return occidental->glyphs[index];
    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index,
        occidental->filename,
        occidental->nglyphs
    );
    return NULL;
}

futer_font_hershey_glyph_t *
futer_font_hershey_glyph_get_by_glyph_index(uint16_t index) {
    uint16_t lo, hi;

    lo = 0;
    hi = occidental->nglyphs - 1;
    if (index < occidental->glyphs[lo]->index
        || index > occidental->glyphs[hi]->index) {
        eprintf(
            "index %d out of bounds for font file %s, index range %d - %d.\n",
            index,
            occidental->filename,
            occidental->glyphs[lo]->index,
            occidental->glyphs[hi]->index
        );
        return NULL;
    }
    if (index == occidental->glyphs[lo]->index)
        return occidental->glyphs[lo];
    if (index == occidental->glyphs[hi]->index)
        return occidental->glyphs[hi];

    while (1) {
        int16_t mid;
        mid = lo + ((hi - lo) >> 1);

#if 0
        dprintf(D_WTF "index %d lo %4d (%4d) mid %4d hi %4d (%d)\n",
                index, lo, occidental->glyphs[lo]->index, mid, hi,
                occidental->glyphs[hi]->index);
#endif

        if (index == occidental->glyphs[hi]->index)
            return occidental->glyphs[hi];
        else if (index == occidental->glyphs[lo]->index)
            return occidental->glyphs[lo];
        else if (index == occidental->glyphs[mid]->index)
            return occidental->glyphs[mid];
        else if (hi - lo < 2) return NULL;
        else if (index > occidental->glyphs[mid]->index) lo = mid;
        else if (index < occidental->glyphs[mid]->index) hi = mid;
        else {
            debugprintf(D_WTF "hershey glyph %d not found\n", index);
            return NULL;
        }
    }
}

futer_polysegment_t *
futer_font_hershey_glyph_get_polylines_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index]->meta->segments;

    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index,
        occidental->filename,
        occidental->nglyphs
    );
    return NULL;
}

void futer_font_hershey_glyph_print_info_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        futer_font_hershey_glyph_print_info(occidental->glyphs[index]);
    else
        eprintf(
            "index %d out of bounds for font file %s, which has %d entries.\n",
            index,
            occidental->filename,
            occidental->nglyphs
        );
}

void futer_font_hershey_glyph_print_info(
    futer_font_hershey_glyph_t *glyfp
) {
    eprintf(" -- index %d\n", glyfp->index);
    if (glyfp->meta->desc)
        eprintf(" -- description %s\n", glyfp->meta->desc);
    eprintf(
        " -- extents: %d x %d\n",
        glyfp->extent_width,
        glyfp->extent_height
    );
    eprintf(" -- left: %d right %d\n", glyfp->left, glyfp->right);
}

futer_font_hershey_subclass_t *futer_font_hershey_get_class_by_spec(
    const hershey_subclass_specifier_t *spec
) {
    futer_font_hershey_subclass_t *ret;

    ret = NULL;

    for (int i = 0; i < nsubclasses; i++) {
        if (spec->character_class
            && subclasses[i]->spec->character_class
                   != spec->character_class)
            continue;
        if (spec->style && subclasses[i]->spec->style != spec->style)
            continue;
        if (spec->stroke && subclasses[i]->spec->stroke != spec->stroke)
            continue;
        if (spec->taper && subclasses[i]->spec->taper != spec->taper)
            continue;
        if (spec->size && subclasses[i]->spec->size != spec->size)
            continue;

        return subclasses[i];
    }

    return ret;
}

uint16_t futer_font_get_index_max(void) { return nfonts; }

futer_font_hershey_t *futer_font_get_by_index(uint16_t n) {
    if (n < nfonts && fonts[n]) return fonts[n];
    else return NULL;
}

futer_font_hershey_t *futer_font_get_by_name(const char *name) {
    for (int i = 0; i < nfonts; i++)
        if (!strcmp(fonts[i]->name, name)) return fonts[i];

    return NULL;
}

/* context should be an allocated zeroed uint16_t*
 */
futer_choice_t *futer_font_choices_callback(void *context) {
    futer_choice_t *ret;
    uint16_t *indexp;

    if (!context) NOPE("null context");

    indexp = (uint16_t *) context;


    if (fonts[*indexp]) {
        ret = futer_choice_new(
            *indexp, futer_string_new(fonts[*indexp]->name)
        );
    } else ret = NULL;

    if (*indexp == nfonts - 1) *indexp = 0xFFFF;
    else indexp++;

    return ret;
}

static void hershey_create_classes(futer_fontdata_hershey_t *font) {
    hershey_subclass_specifier_t spec;
    futer_font_hershey_subclass_t *gothic_numeral_cp;
    int n;

    memset(&spec, 0, sizeof spec);

    nsubclasses = FUTER_HERSHEY_FONT_SUBCLASSES;

    calloc_and_check(
        subclasses, nsubclasses, sizeof(futer_font_hershey_t *)
    );

    for (int i = 0; i < nsubclasses; i++) {
        calloc_and_check(
            subclasses[i], 1, sizeof(futer_font_hershey_subclass_t)
        );

        subclasses[i]->spec = &hershey_subclass_map[i].spec;

        calloc_and_check(
            subclasses[i]->glyphs,
            hershey_subclass_map[i].nentries,
            sizeof(futer_font_hershey_glyph_t *)
        );

        for (int gi = hershey_subclass_map[i].from;
             gi <= hershey_subclass_map[i].to;
             gi++) {
            subclasses[i]->glyphs[subclasses[i]->nglyphs] =
                futer_font_hershey_glyph_get_by_glyph_index(gi);
            if (subclasses[i]->glyphs[subclasses[i]->nglyphs])
                subclasses[i]->nglyphs++;
        }
    }

    spec.stroke       = HERSHEY_STROKE_UNIPLEX;
    spec.taper        = HERSHEY_TAPER_GOTHIC;
    spec.style        = HERSHEY_STYLE_ROMAN;

    gothic_numeral_cp = futer_font_hershey_get_class_by_spec(&spec);

    if (!gothic_numeral_cp) NOPE("this should not be missing");

    nfonts = FUTER_HERSHEY_FONT_SUBCLASSES;

    calloc_and_check(fonts, nfonts, sizeof(futer_font_hershey_t *));
    n = 0;

    for (int sti = 1; sti < FUTER_HERSHEY_FONT_STYLES; sti++) {
        for (int stri = 1; stri < FUTER_HERSHEY_FONT_STROKES; stri++) {
            for (int ti = 1; ti < FUTER_HERSHEY_FONT_TAPERS; ti++) {
                for (int szi = 1; szi < FUTER_HERSHEY_FONT_SIZES;
                     szi++) {
                    futer_font_hershey_t *fontp;
                    /* skip this as a superclass as it only contains numerals
		     * and those will be used for all the other gothics.
		     */
                    if (stri == HERSHEY_STROKE_UNIPLEX
                        && ti == HERSHEY_TAPER_GOTHIC
                        && sti == HERSHEY_STYLE_ROMAN)
                        continue;

                    calloc_and_check(
                        fontp, 1, sizeof(futer_font_hershey_t)
                    );

                    memset(&spec, 0, sizeof spec);
                    spec.style           = sti;
                    spec.stroke          = stri;
                    spec.taper           = ti;
                    spec.size            = szi;

                    spec.character_class = HERSHEY_CCLASS_LC;
                    fontp->lc =
                        futer_font_hershey_get_class_by_spec(&spec);

                    spec.character_class = HERSHEY_CCLASS_UC;
                    fontp->uc =
                        futer_font_hershey_get_class_by_spec(&spec);

                    spec.character_class = HERSHEY_CCLASS_NUMERAL;

                    if (ti == HERSHEY_TAPER_GOTHIC
                        && (fontp->lc || fontp->uc)) {
                        fontp->numerals = gothic_numeral_cp;
                    } else {
                        fontp->numerals =
                            futer_font_hershey_get_class_by_spec(&spec);
                        if (!fontp->numerals) {
                            ;
                        }
                    }

                    if (szi == HERSHEY_SIZE_INDEXICAL)
                        fontp->lineheight = 16;
                    else if (szi == HERSHEY_SIZE_CARTOGRAPHICAL)
                        fontp->lineheight = 9;
                    else fontp->lineheight = 32;

                    if (fontp->lc || fontp->uc || fontp->numerals) {
                        fonts[n] = fontp;

                        {
                            char namebuf[64];
                            char *namebufp;

                            namebufp = namebuf;

                            if (sti > 1)
                                namebufp += sprintf(
                                    namebufp,
                                    "%s ",
                                    hershey_font_style_map[sti].desc
                                );
                            if (ti > 1)
                                namebufp += sprintf(
                                    namebufp,
                                    "%s ",
                                    hershey_font_taper_map[ti].desc
                                );
                            if (stri > 1)
                                namebufp += sprintf(
                                    namebufp,
                                    "%s ",
                                    hershey_font_stroke_map[stri].desc
                                );
                            namebufp += sprintf(
                                namebufp,
                                "%s",
                                hershey_font_size_map[szi].desc
                            );

                            fonts[n]->name = strdup(namebuf);
                        }

                        if (fonts[n]->uc->spec->size
                            == HERSHEY_SIZE_PRINCIPAL)
                            fonts[n]->em = 32;
                        else if (fonts[n]->uc->spec->size
                                 == HERSHEY_SIZE_INDEXICAL)
                            fonts[n]->em = 21;
                        else
                            fonts[n]->em =
                                fonts[n]->uc->glyphs[12]->extent_width;
#if 0
                        dprintf(D_FONT "font: %2d %-30s %2d px em  ", n,
                                fonts[n]->name, fonts[n]->em);

                        if (fonts[n]->uc)
                            dprintf("ABC ");
                        if (fonts[n]->lc)
                            dprintf("abc ");
                        if (fonts[n]->numerals)
                            dprintf("123 ");
                        dprintf("\n");
#endif
                        n++;
                    } else {
                        free(fontp);
                    }
                }
            }
        }

        nfonts = n;
    }
    reallocarray_and_check(fonts, n, sizeof(futer_font_hershey_t *));
}

static futer_fontdata_hershey_t *hershey_load_file(char *path) {
    futer_fontdata_hershey_t *font;
    futer_font_hershey_glyph_t **glyfp;
    char *line = NULL;
    FILE *fp;
    size_t len;
    int alloc;

    len   = 0;
    alloc = 0;
    fp    = fopen(path, "r");

    if (fp == NULL) {
        eprintf("hershey_load_file(): ");
        perror(path);
        exit(-1);
    }

    while (getline(&line, &len, fp) != -1) {
        alloc++;
    }

    rewind(fp);

    calloc_and_check(font, 1, sizeof(futer_fontdata_hershey_t));

    font->filename = strdup(path);

    calloc_and_check(
        font->glyphs,
        alloc + 4,
        sizeof(futer_fontdata_hershey_glyph_t *)
    );
    font->nglyphs = 0;

    glyfp         = font->glyphs;

    while (getline(&line, &len, fp) != -1) {
        *glyfp = hershey_process_line(line, len);
        glyfp++;
        font->nglyphs++;
    }

    debugprintf(
        D_FONT "%s: %d glyphs\n",
        basename(path),
        (int) (glyfp - font->glyphs)
    );

    /* add a couple of special cases.
     */
    calloc_and_check(
        font->glyphs[font->nglyphs],
        1,
        sizeof(futer_font_hershey_glyph_t)
    );
    calloc_and_check(
        font->glyphs[font->nglyphs]->meta,
        1,
        sizeof(futer_font_glyph_meta_t)
    );
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_SPACE;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Space");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_space = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(
        font->glyphs[font->nglyphs],
        1,
        sizeof(futer_font_hershey_glyph_t)
    );
    calloc_and_check(
        font->glyphs[font->nglyphs]->meta,
        1,
        sizeof(futer_font_glyph_meta_t)
    );
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_END_OF_STRING;
    font->glyphs[font->nglyphs]->meta->desc = strdup("End of string");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_end_of_string = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(
        font->glyphs[font->nglyphs],
        1,
        sizeof(futer_font_hershey_glyph_t)
    );
    calloc_and_check(
        font->glyphs[font->nglyphs]->meta,
        1,
        sizeof(futer_font_glyph_meta_t)
    );
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_END_OF_STRING;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Newline");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_newline = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(
        font->glyphs[font->nglyphs],
        1,
        sizeof(futer_font_hershey_glyph_t)
    );
    calloc_and_check(
        font->glyphs[font->nglyphs]->meta,
        1,
        sizeof(futer_font_glyph_meta_t)
    );
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_UNMAPPED;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Unmapped");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_unmapped = font->glyphs[font->nglyphs];
    font->nglyphs++;

    fclose(fp);

    if (line) free(line);

    return font;
}

void futer_font_hershey_init(char *fontfile) {
    char *defaultfile = HERSHEY_DATA_DIR "occidental.hershey";

    if (fontfile) occidental = hershey_load_file(fontfile);
    else occidental = hershey_load_file(defaultfile);

    hershey_create_classes(occidental);

    if (!occidental) exit(-1);
}

futer_fontdata_hershey_t *futer_fontdata_hershey_get(void) {
    return occidental;
}
