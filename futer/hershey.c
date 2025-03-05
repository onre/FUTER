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
    {'.', 1210}, {',', 1211},  {':', 1212}, {';', 1213}, {'!', 1214},
    {'?', 1215}, {'\'', 1216}, {'*', 1219}, {'(', 1221}, {')', 1222},
    {'[', 1223}, {']', 1224},  {'{', 1225}, {'}', 1226},
};

const unicode_hershey_map_t hershey_special_map[] = {
    {'.', 1210}, {',', 1211},  {':', 1212}, {';', 1213}, {'!', 1214},
    {'?', 1215}, {'\'', 1216}, {'*', 1219}, {'(', 1221}, {')', 1222},
    {'[', 1223}, {']', 1224},  {'{', 1225}, {'}', 1226}, {'-', 1231},
    {'+', 1232}, {'=', 1238},  {'<', 1241}, {'>', 1242}, {'%', 1271},
    {'&', 1272}, {'@', 1273},  {'$', 1274}, {0}};

static void
hershey_calc_polylines(futer_fontdata_hershey_glyph_t *glyfdata) {
    futer_polyline **plp;
    /* goddammit, mr. Campbell! */
    calloc_and_check(glyfdata->glyph->meta->polylines, glyfdata->nsegs,
                     sizeof(futer_polyline *));

    glyfdata->glyph->meta->apolylines = glyfdata->nsegs;

    for (int i = 0; i < glyfdata->nsegs; i++)
        glyfdata->glyph->meta->polylines[i] =
            futer_polyline_new(glyfdata->seglens[i]);

    plp = &glyfdata->glyph->meta->polylines[0];

    glyfdata->glyph->meta->npolylines = 1;

    for (int i = 0; i < glyfdata->nverts; i++) {
        if ((*plp)->npoints == (*plp)->apoints) {
            plp++;
            glyfdata->glyph->meta->npolylines++;
        }

        futer_polyline_add_point(*plp, glyfdata->verts[i]->x,
                                 glyfdata->verts[i]->y);
    }

    if (glyfdata->glyph->meta->npolylines
        > glyfdata->glyph->meta->apolylines)
        NOPE("got more than asked for");
}

/**
 * all coords relative to ascii R. R itself = pen up.
 */

static futer_font_hershey_glyph_t *hershey_process_line(char *line,
                                                        int len) {
    futer_font_hershey_glyph_t *glyfp;
    futer_font_glyph_meta_t *glyfmeta;
    futer_fontdata_hershey_glyph_t *glyfdata;
    char *tptr, *lptr;
    int16_t maxy, miny;
    uint8_t *seglenp, nverts;

    if (len < 10) {
        dprintf(D_FONT "ignoring line with less than 10 chars\n");
        return NULL;
    }

    lptr = line;

    calloc_and_check(glyfp, 1, sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(glyfdata, 1,
                     sizeof(futer_fontdata_hershey_glyph_t));
    calloc_and_check(glyfmeta, 1, sizeof(futer_font_glyph_meta_t));

    glyfp->meta     = glyfmeta;

    glyfdata->glyph = glyfp;

    calloc_and_check(tptr, 1, 6);

    memcpy(tptr, lptr, 5);
    glyfp->index = atoi(tptr);

    memset(tptr, 0, 6);
    lptr += 5;

    memcpy(tptr, lptr, 3);
    nverts = atoi(tptr) - 1;
    lptr += 3;

    free(tptr);

    glyfp->left = *lptr - 'R';
    lptr++;

    glyfp->right = *lptr - 'R';
    lptr++;

    glyfdata->nsegs = 1;

    tptr            = lptr;

    /* count segments and vertices */
    for (int i = 0; i < nverts; i++) {
        int16_t x, y;

        x = *tptr - 'R';
        tptr++;
        y = *tptr - 'R';
        tptr++;

        if (x == -50 && y == 0)
            glyfdata->nsegs++;
        else
            glyfdata->nverts++;
    }

    /* now that we know how many segments we have, let's allocate
     * some pointers to pointer lists...
     */
    calloc_and_check(glyfdata->verts, glyfdata->nverts,
                     sizeof(futer_point *));

    /* ...and some more to store segment lengths to make polyline
     * allocation easier.
     */
    calloc_and_check(glyfdata->seglens, glyfdata->nsegs,
                     sizeof(uint8_t));

    seglenp = glyfdata->seglens;

    /* ...and then we fill them. note the horrible loop variable trick
     * to keep things in sync.
     */
    for (int i = 0; i < glyfdata->nverts; i++) {
        int16_t x, y;

        x = *lptr - 'R';
        lptr++;
        y = *lptr - 'R';
        lptr++;

        if (x == -50 && y == 0) {
            seglenp++;
            i--;
        } else {
            (*seglenp)++;
            glyfdata->verts[i] = futer_point_new(x, y);
        }
    }

    /* then we calculate extents.
     */
    maxy = miny = 0;

    for (int i = 0; i < glyfdata->nverts; i++) {
        if (glyfdata->verts[i]->y > maxy)
            maxy = glyfdata->verts[i]->y;
        if (glyfdata->verts[i]->y < miny)
            miny = glyfdata->verts[i]->y;
    }

    glyfp->extent_width  = glyfp->right - glyfp->left;
    glyfp->extent_height = maxy - miny;

    glyfp->down          = maxy;
    glyfp->up            = miny;

    /* if we can assign a nice description to the glyph, that's
     * exactly the thing we're going to do.
     */
    for (int i = 0; i < HERSHEY_INDEX_ITEMS; i++)
        if (hershey_index[i].index == glyfp->index)
            glyfp->meta->desc = strdup(hershey_index[i].desc);

    /* fingers crossed.
     */
    hershey_calc_polylines(glyfdata);
    free(glyfdata);

    return glyfp;
}

futer_font_hershey_glyph_t *
futer_font_hershey_glyph_get_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index];
    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index, occidental->filename, occidental->nglyphs);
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
            index, occidental->filename, occidental->glyphs[lo]->index,
            occidental->glyphs[hi]->index);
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
        else if (hi - lo < 2)
            return NULL;
        else if (index > occidental->glyphs[mid]->index)
            lo = mid;
        else if (index < occidental->glyphs[mid]->index)
            hi = mid;
        else {
            dprintf(D_WTF "hershey glyph %d not found\n", index);
            return NULL;
        }
    }
}

futer_polyline **
futer_font_hershey_glyph_get_polylines_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index]->meta->polylines;

    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index, occidental->filename, occidental->nglyphs);
    return NULL;
}

void futer_font_hershey_glyph_print_info_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        futer_font_hershey_glyph_print_info(occidental->glyphs[index]);
    else
        eprintf(
            "index %d out of bounds for font file %s, which has %d entries.\n",
            index, occidental->filename, occidental->nglyphs);
}

void futer_font_hershey_glyph_print_info(
    futer_font_hershey_glyph_t *glyfp) {
    eprintf(" -- index %d\n", glyfp->index);
    if (glyfp->meta->desc)
        eprintf(" -- description %s\n", glyfp->meta->desc);
    eprintf(" -- extents: %d x %d\n", glyfp->extent_width,
            glyfp->extent_height);
    eprintf(" -- left: %d right %d\n", glyfp->left, glyfp->right);
}

futer_font_hershey_subclass_t *futer_font_hershey_get_class_by_spec(
    const hershey_subclass_specifier_t *spec) {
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

#if 0
futer_font_hershey_t **futer_font_hershey_get_classes_by_spec(
    const hershey_subclass_specifier_t *spec) {
    futer_font_hershey_t **ret;
    size_t n;

    calloc_and_check(ret, nfonts, sizeof(futer_font_hershey_t *));
    n = 0;

    for (int i = 0; i < nfonts; i++) {
        if (spec->character_class
            && fonts[i]->spec->cfont != spec->cfont)
            continue;
        if (spec->family && fonts[i]->spec->family != spec->family)
            continue;
        if (spec->script && fonts[i]->spec->script != spec->script)
            continue;
        if (spec->size && fonts[i]->spec->size != spec->size)
            continue;
        ret[n] = fonts[i];
        n++;
    }

    classes[n] = NULL;

    reallocarray_and_check(ret, n, sizeof(futer_font_hershey_class *));

    return ret;
}
#endif

uint16_t futer_font_get_index_max(void) { return nfonts; }

futer_font_hershey_t *futer_font_get_by_index(uint16_t n) {
    if (n < nfonts && fonts[n])
        return fonts[n];
    else
        return NULL;
}

futer_font_hershey_t *futer_font_get_by_name(const char *name) {
    for (int i = 0; i < nfonts; i++)
        if (!strcmp(fonts[i]->name, name))
            return fonts[i];

    return NULL;
}

/* context should be an allocated zeroed uint16_t*
 */
futer_choice_t *futer_font_choices_callback(void *context) {
    futer_choice_t *ret;
    uint16_t *indexp;

    if (!context)
        NOPE("null context");

    indexp = (uint16_t *) context;


    if (fonts[*indexp]) {
        ret = futer_choice_new(*indexp,
                               futer_string_new(fonts[*indexp]->name));
    } else
        ret = NULL;

    if (*indexp == nfonts - 1)
        *indexp = 0xFFFF;
    else
        indexp++;

    return ret;
}

static void hershey_create_classes(futer_fontdata_hershey_t *font) {
    hershey_subclass_specifier_t spec;
    futer_font_hershey_subclass_t *gothic_numeral_cp;
    int n;

    memset(&spec, 0, sizeof spec);

    nsubclasses = FUTER_HERSHEY_FONT_SUBCLASSES;

    calloc_and_check(subclasses, nsubclasses,
                     sizeof(futer_font_hershey_t *));

    for (int i = 0; i < nsubclasses; i++) {
        calloc_and_check(subclasses[i], 1,
                         sizeof(futer_font_hershey_subclass_t));

        subclasses[i]->spec = &hershey_subclass_map[i].spec;

        calloc_and_check(subclasses[i]->glyphs,
                         hershey_subclass_map[i].nentries,
                         sizeof(futer_font_hershey_glyph_t *));

        for (int gi = hershey_subclass_map[i].from;
             gi <= hershey_subclass_map[i].to; gi++) {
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

    if (!gothic_numeral_cp)
        NOPE("this should not be missing");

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

                    calloc_and_check(fontp, 1,
                                     sizeof(futer_font_hershey_t));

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
                    else
                        fontp->lineheight = 32;

                    if (fontp->lc || fontp->uc || fontp->numerals) {
                        fonts[n] = fontp;

                        {
                            char namebuf[64];
                            char *namebufp;

                            namebufp = namebuf;

                            if (sti > 1)
                                namebufp += sprintf(
                                    namebufp, "%s ",
                                    hershey_font_style_map[sti].desc);
                            if (ti > 1)
                                namebufp += sprintf(
                                    namebufp, "%s ",
                                    hershey_font_taper_map[ti].desc);
                            if (stri > 1)
                                namebufp += sprintf(
                                    namebufp, "%s ",
                                    hershey_font_stroke_map[stri].desc);
                            namebufp += sprintf(
                                namebufp, "%s",
                                hershey_font_size_map[szi].desc);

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

                        dprintf(D_FONT "font: %2d %-30s %2d px em  ", n,
                                fonts[n]->name, fonts[n]->em);

                        if (fonts[n]->uc)
                            dprintf("ABC ");
                        if (fonts[n]->lc)
                            dprintf("abc ");
                        if (fonts[n]->numerals)
                            dprintf("123 ");
                        dprintf("\n");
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

    calloc_and_check(font->glyphs, alloc + 4,
                     sizeof(futer_fontdata_hershey_glyph_t *));
    font->nglyphs = 0;

    glyfp         = font->glyphs;

    while (getline(&line, &len, fp) != -1) {
        *glyfp = hershey_process_line(line, len);
        glyfp++;
        font->nglyphs++;
    }

    dprintf(D_FONT "%s: %d glyphs\n", basename(path),
            (int) (glyfp - font->glyphs));

    /* add a couple of special cases.
     */
    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(font->glyphs[font->nglyphs]->meta, 1,
                     sizeof(futer_font_glyph_meta_t));
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_SPACE;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Space");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_space = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(font->glyphs[font->nglyphs]->meta, 1,
                     sizeof(futer_font_glyph_meta_t));
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_END_OF_STRING;
    font->glyphs[font->nglyphs]->meta->desc = strdup("End of string");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_end_of_string = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(font->glyphs[font->nglyphs]->meta, 1,
                     sizeof(futer_font_glyph_meta_t));
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_END_OF_STRING;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Newline");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_newline = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph_t));
    calloc_and_check(font->glyphs[font->nglyphs]->meta, 1,
                     sizeof(futer_font_glyph_meta_t));
    font->glyphs[font->nglyphs]->meta->type = FUTER_GLYPH_UNMAPPED;
    font->glyphs[font->nglyphs]->meta->desc = strdup("Unmapped");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_unmapped = font->glyphs[font->nglyphs];
    font->nglyphs++;

    fclose(fp);

    if (line)
        free(line);

    return font;
}

void futer_font_hershey_init(char *fontfile) {
    char *defaultfile = HERSHEY_DATA_DIR "occidental.hershey";

    if (fontfile)
        occidental = hershey_load_file(fontfile);
    else
        occidental = hershey_load_file(defaultfile);

    hershey_create_classes(occidental);

    if (!occidental)
        exit(-1);
}

futer_fontdata_hershey_t *futer_fontdata_hershey_get(void) {
    return occidental;
}
