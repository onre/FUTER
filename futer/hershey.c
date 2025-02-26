#include "futer.h"
#include "hershey.h"
#include "hershey_index.h"
#include "hershey_unicode_map.h"
#include "hershey_classes.h"
#include "../os.h"
#include "../x11.h"

static futer_font_hershey *occidental;
static futer_font_hershey_class **classes;
static futer_font_hershey_superclass **superclasses;
static int nclasses, nsuperclasses;

futer_font_hershey_glyph *futer_font_hershey_space         = NULL;
futer_font_hershey_glyph *futer_font_hershey_end_of_string = NULL;
futer_font_hershey_glyph *futer_font_hershey_unmapped      = NULL;

/**
 * all coords relative to ascii R. R itself = pen up.
 */

futer_font_hershey_glyph *futer_font_hershey_process_line(char *line,
                                                          int len) {
    futer_font_hershey_glyph *glyfp;
    futer_point *p;
    char *tptr, *lptr;
    int16_t maxy, miny;
    uint8_t *seglenp, nverts;

    if (len < 10) {
        dprintf(D_FONT "ignoring line with less than 10 chars\n");
        return NULL;
    }

    lptr = line;

    calloc_and_check(glyfp, 1, sizeof(futer_font_hershey_glyph));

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

    glyfp->nsegs = 1;

    tptr         = lptr;

    /* count segments and vertices */
    for (int i = 0; i < nverts; i++) {
        int16_t x, y;

        x = *tptr - 'R';
        tptr++;
        y = *tptr - 'R';
        tptr++;

        if (x == -50 && y == 0)
            glyfp->nsegs++;
        else
            glyfp->nverts++;
    }

    /* now that we know how many segments we have, let's allocate
     * some pointers to pointer lists...
     */
    calloc_and_check(glyfp->verts, glyfp->nverts,
                     sizeof(futer_point *));

    /* ...and some more to store segment lengths to make polyline
     * allocation easier.
     */
    calloc_and_check(glyfp->seglens, glyfp->nsegs, sizeof(uint8_t));

    seglenp = glyfp->seglens;

    /* ...and then we fill them. note the horrible loop variable trick
     * to keep things in sync.
     */
    for (int i = 0; i < glyfp->nverts; i++) {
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
            glyfp->verts[i] = futer_point_new(x, y);
        }
    }

    /* then we calculate extents.
     */
    maxy = miny = 0;

    for (int i = 0; i < glyfp->nverts; i++) {
        if (glyfp->verts[i]->y > maxy)
            maxy = glyfp->verts[i]->y;
        if (glyfp->verts[i]->y < miny)
            miny = glyfp->verts[i]->y;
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
            glyfp->desc = strdup(hershey_index[i].desc);

    /* fingers crossed.
     */
    futer_font_hershey_calc_polylines(glyfp);

    return glyfp;
}

void futer_font_hershey_calc_polylines(
    futer_font_hershey_glyph *glyfp) {
    futer_polyline *current, *t, **plp;
    futer_point **pp;
    /* goddammit, mr. Campbell! */
    uint8_t *curseglen;
    calloc_and_check(glyfp->polylines, glyfp->nsegs,
                     sizeof(futer_polyline *));

    glyfp->apolylines = glyfp->nsegs;

    curseglen         = glyfp->seglens;

    for (int i = 0; i < glyfp->nsegs; i++)
        glyfp->polylines[i] = futer_polyline_new(glyfp->seglens[i]);

    plp               = &glyfp->polylines[0];

    glyfp->npolylines = 1;

    for (int i = 0; i < glyfp->nverts; i++) {
        if ((*plp)->npoints == (*plp)->apoints) {
            plp++;
            glyfp->npolylines++;
        }

        futer_polyline_add_point(*plp, glyfp->verts[i]->x,
                                 glyfp->verts[i]->y);
    }

    if (glyfp->npolylines > glyfp->apolylines)
        NOPE("got more than asked for");
}

futer_font_hershey_glyph *
futer_font_hershey_glyph_get_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index];
    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index, occidental->filename, occidental->nglyphs);
    return NULL;
}

futer_font_hershey_glyph *
futer_font_hershey_glyph_get_by_glyph_index(uint16_t index) {
    futer_font_hershey_glyph *ret;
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

    ret = NULL;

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
huter_font_ershey_glyph_get_polylines_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index]->polylines;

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
    futer_font_hershey_glyph *glyfp) {
    eprintf(" -- index %d\n", glyfp->index);
    if (glyfp->desc)
        eprintf(" -- description %s\n", glyfp->desc);
    eprintf(" -- %d vertices\n", glyfp->nverts);
    eprintf(" -- extents: %d x %d\n", glyfp->extent_width,
            glyfp->extent_height);
    eprintf(" -- left: %d right %d\n", glyfp->left, glyfp->right);
}

futer_font_hershey_class *
futer_font_hershey_get_class_by_spec(hershey_class_specifier_t *spec) {
    futer_font_hershey_class *ret;

    ret = NULL;

    for (int i = 0; i < nclasses; i++)
        if (classes[i]->spec->cclass == spec->cclass
            && classes[i]->spec->family == spec->family
            && classes[i]->spec->script == spec->script
            && classes[i]->spec->size == spec->size)
            return classes[i];

    return ret;
}

void futer_font_hershey_create_classes(futer_font_hershey *font) {
    hershey_class_specifier_t spec;
    int n;

    nclasses = HERSHEY_CLASS_MAP_ITEMS;

    calloc_and_check(classes, nclasses,
                     sizeof(futer_font_hershey_class *));


    for (int i = 0; i < nclasses; i++) {
        calloc_and_check(classes[i], 1,
                         sizeof(futer_font_hershey_class));

        classes[i]->spec = &hershey_class_map[i].spec;

        calloc_and_check(classes[i]->glyphs,
                         hershey_class_map[i].nentries,
                         sizeof(futer_font_hershey_glyph *));

        for (int gi = hershey_class_map[i].from;
             gi <= hershey_class_map[i].to; gi++) {
            classes[i]->glyphs[classes[i]->nglyphs] =
                futer_font_hershey_glyph_get_by_glyph_index(gi);
            if (classes[i]->glyphs[classes[i]->nglyphs])
                classes[i]->nglyphs++;
        }
    }

    nsuperclasses = HERSHEY_CLASS_MAP_FAMILIES
                    * HERSHEY_CLASS_MAP_SCRIPTS
                    * HERSHEY_CLASS_MAP_SIZES;

    calloc_and_check(superclasses, nsuperclasses,
                     sizeof(futer_font_hershey_superclass *));
    n = 0;

    for (int fi = 1; fi < HERSHEY_CLASS_MAP_FAMILIES; fi++) {
        for (int scri = 1; scri < HERSHEY_CLASS_MAP_SCRIPTS; scri++) {
            for (int szi = 1; szi < HERSHEY_CLASS_MAP_SIZES; szi++) {
                futer_font_hershey_superclass *scp;
                calloc_and_check(scp, 1,
                                 sizeof(futer_font_hershey_superclass));

                memset(&spec, 0, sizeof spec);
                spec.family = fi;
                spec.script = scri;
                spec.size   = szi;

                spec.cclass = HERSHEY_CLASS_LC;
                scp->lc = futer_font_hershey_get_class_by_spec(&spec);

                spec.cclass = HERSHEY_CLASS_UC;
                scp->uc = futer_font_hershey_get_class_by_spec(&spec);

                spec.cclass = HERSHEY_CLASS_NUMERALS;
                scp->numerals =
                    futer_font_hershey_get_class_by_spec(&spec);

                if (scp->lc || scp->uc || scp->numerals) {
                    superclasses[n] = scp;

                    asprintf(&superclasses[n]->name, "%s %s%s",
                             hershey_family_keywords[fi],
                             hershey_script_keywords[scri],
                             ((szi == 1) ? " small" : ""));

                    if (superclasses[n]->uc)
                        superclasses[n]->em = superclasses[n]
                                                  ->uc->glyphs[12]
                                                  ->extent_width;

                    dprintf(D_FONT "font: %2d %-30s %2d px em  ", n,
                            superclasses[n]->name, superclasses[n]->em);

                    if (superclasses[n]->uc)
                        dprintf("ABC ");
                    if (superclasses[n]->lc)
                        dprintf("abc ");
                    if (superclasses[n]->numerals)
                        dprintf("123 ");
                    dprintf("\n");
                    n++;
                } else {
                    free(scp);
                }
            }
        }
    }
}

futer_font_hershey_superclass *
futer_font_hershey_superclass_get_by_index(uint16_t n) {
    if (n < nsuperclasses && superclasses[n])
        return superclasses[n];
    else
        return NULL;
}

futer_font_hershey *futer_font_hershey_load_file(char *path) {
    futer_font_hershey *font;
    futer_font_hershey_glyph **glyfp;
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

    calloc_and_check(font, 1, sizeof(futer_font_hershey));

    font->filename = strdup(path);

    calloc_and_check(font->glyphs, alloc + 3,
                     sizeof(futer_font_hershey_glyph *));
    font->nglyphs = 0;

    glyfp         = font->glyphs;

    while (getline(&line, &len, fp) != -1) {
        *glyfp = futer_font_hershey_process_line(line, len);
        glyfp++;
        font->nglyphs++;
    }

    dprintf(D_FONT "hershey_load_file(): %s: %d glyphs loaded\n", path,
            (int) (glyfp - font->glyphs));

    /* add a couple of special cases.
     */
    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph));
    font->glyphs[font->nglyphs]->type = FUTER_GLYPH_SPACE;
    font->glyphs[font->nglyphs]->desc = strdup("Space");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_space = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph));
    font->glyphs[font->nglyphs]->type = FUTER_GLYPH_END_OF_STRING;
    font->glyphs[font->nglyphs]->desc = strdup("End of string");
    font->glyphs[font->nglyphs]->index =
        font->glyphs[font->nglyphs - 1]->index + 1;

    futer_font_hershey_end_of_string = font->glyphs[font->nglyphs];
    font->nglyphs++;

    calloc_and_check(font->glyphs[font->nglyphs], 1,
                     sizeof(futer_font_hershey_glyph));
    font->glyphs[font->nglyphs]->type = FUTER_GLYPH_UNMAPPED;
    font->glyphs[font->nglyphs]->desc = strdup("Unmapped");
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
        occidental = futer_font_hershey_load_file(fontfile);
    else
        occidental = futer_font_hershey_load_file(defaultfile);

    futer_font_hershey_create_classes(occidental);

    if (!occidental)
        exit(-1);
}

futer_font_hershey *futer_font_hershey_get(void) { return occidental; }
