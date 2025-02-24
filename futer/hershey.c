#include "futer.h"
#include "hershey.h"
#include "hershey_index.h"
#include "../os.h"
#include "../x11.h"

static futer_font_hershey *occidental;

/**
 * all coords relative to ascii R. R itself = pen up.
 */

futer_font_hershey_glyph *futer_font_hershey_process_line(char *line,
                                                          int len) {
    futer_font_hershey_glyph *glyfp;
    futer_point *p;
    char *tptr, *lptr;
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
#if 1
    if (glyfp->index != 609)
        return NULL;
#endif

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

    /* if we can assign a nice description to the glyph, that's
     * exactly the thing we're going to do.
     */
    for (int i = 0; i < HERSHEY_INDEX_ITEMS; i++)
        if (hershey_index_txt[i].index == glyfp->index)
            glyfp->desc = strdup(hershey_index_txt[i].desc);

    /* fingers crossed.
     */
    futer_font_hershey_calc_polylines(glyfp);

    return glyfp;
}

void futer_font_hershey_calc_polylines(
    futer_font_hershey_glyph *glyfp) {
    futer_polyline *current, *t, **plp;
    futer_point **pp;
    int16_t maxy, miny;
    /* goddammit, mr. Campbell! */
    uint8_t *curseglen;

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
        NOPE(" got more than asked for ");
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

    calloc_and_check(font->glyphs, alloc + 1,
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

    *glyfp = NULL;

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

    if (!occidental)
        exit(-1);
}

futer_font_hershey *futer_font_hershey_get(void) { return occidental; }
