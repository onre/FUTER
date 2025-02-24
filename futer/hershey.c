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
    int cnt, cnt2;

    if (len < 10) {
        dprintf(
            "hershey_process_line(): ignoring line with less than 10 chars\n");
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
    glyfp->nverts = atoi(tptr) - 1;

    free(tptr);
    lptr += 3;

    glyfp->left = *lptr - 'R';
    lptr++;

    glyfp->right = *lptr - 'R';
    lptr++;

    calloc_and_check(glyfp->verts, glyfp->nverts + 1,
                     sizeof(futer_point *));

    cnt  = 1;
    cnt2 = 0;
    for (int i = 0; i < glyfp->nverts; i++) {
        int16_t x, y;

        x = *lptr - 'R';
        lptr++;
        y = *lptr - 'R';
        lptr++;

        glyfp->verts[i] = futer_point_new(x, y);

        if (x == -50 && y == 0 || i == glyfp->nverts - 1) {
            glyfp->vertlens[cnt2] = cnt;
            cnt                   = 1;
            cnt2++;
        } else {
            cnt++;
        }
    }

    for (int i = 0; i < HERSHEY_INDEX_ITEMS; i++)
        if (hershey_index_txt[i].index == glyfp->index)
            glyfp->desc = strdup(hershey_index_txt[i].desc);

    futer_font_hershey_calc_polylines(glyfp);

    return glyfp;
}

void futer_font_hershey_calc_polylines(
    futer_font_hershey_glyph *glyfp) {
    futer_polyline *current, *t;
    futer_point **pp;
    int16_t maxy, miny;
    int nlines, i;

    nlines = 1;

    for (i = 0; i < glyfp->nverts; i++) {
        if (glyfp->verts[i]->x == -50 && glyfp->verts[i]->y == 0)
            nlines++;
        if (glyfp->verts[i]->y > maxy)
            maxy = glyfp->verts[i]->y;
        if (glyfp->verts[i]->y < miny)
            miny = glyfp->verts[i]->y;
    }

    t                    = futer_polyline_new(i);
    t->npoints           = 0;

    glyfp->extent_width  = glyfp->right - glyfp->left;
    glyfp->extent_height = maxy - miny;

    glyfp->down          = maxy;
    glyfp->up            = miny;

    calloc_and_check(glyfp->polylines, nlines,
                     sizeof(futer_polyline *));

    glyfp->apolylines = nlines;

    for (int i = 0; i < glyfp->nverts; i++) {
        int16_t x, y;

        if (glyfp->verts[i]->x == -50 && glyfp->verts[i]->y == 0) {
            calloc_and_check(glyfp->polylines[glyfp->npolylines], 1,
                             sizeof(futer_polyline));
            calloc_and_check(
                glyfp->polylines[glyfp->npolylines]->points, t->npoints,
                sizeof(futer_polyline));

            for (int j = 0; j < t->npoints; j++) {
                glyfp->polylines[glyfp->npolylines]->points[j] =
                    futer_point_new(t->points[j]->x, t->points[j]->y);
                glyfp->polylines[glyfp->npolylines]->npoints++;
            }

            t->npoints = 0;
            glyfp->npolylines++;
            continue;
        }

        t->points[t->npoints] =
            futer_point_new(glyfp->verts[i]->x, glyfp->verts[i]->y);
        t->npoints++;
    }
    calloc_and_check(glyfp->polylines[glyfp->npolylines], 1,
                     sizeof(futer_polyline));
    calloc_and_check(glyfp->polylines[glyfp->npolylines]->points,
                     t->npoints, sizeof(futer_polyline));

    for (int j = 0; j < t->npoints; j++) {
        glyfp->polylines[glyfp->npolylines]->points[j] =
            futer_point_new(t->points[j]->x, t->points[j]->y);
        glyfp->polylines[glyfp->npolylines]->npoints++;
    }

    glyfp->npolylines++;
    if (glyfp->npolylines > glyfp->apolylines)
        NOPE(" asldfjk ");
    glyfp->polylines[glyfp->npolylines] = NULL;

#if 0
    dprintf("glyph %d: %d paths\n", glyfp->index, glyfp->npaths);
#endif
    free(t);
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
