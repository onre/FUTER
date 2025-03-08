#include "flucky-luke.h"
#include "os.h"
#include "hershey.h"
#include "hpgl.h"
#include "scaler.h"

#include "x11.h"

#include "futer/futer.h"

static hershey_font *occidental;

/**
 * all coords relative to ascii R. R itself = pen up.
 */

hershey_glyph *hershey_process_line(char *line, int len) {
    hershey_glyph *glyfp;
    point *p;
    char *tptr, *lptr;

    if (len < 10) {
        debugprintf(
            "hershey_process_line(): ignoring line with less than 10 chars\n");
        return NULL;
    }
    lptr  = line;
    glyfp = calloc(1, sizeof(glyfp));
    tptr  = calloc(1, 6);
    memcpy(tptr, lptr, 5);
    glyfp->index = atoi(tptr);
    memset(tptr, 0, 6);
    lptr += 5;
    memcpy(tptr, lptr, 3);
    glyfp->nverts = atoi(tptr) - 1;
    lptr += 3;
    glyfp->left = *lptr - 'R';
    lptr++;
    glyfp->right = *lptr - 'R';
    lptr++;

    glyfp->verts = calloc(glyfp->nverts + 1, sizeof(point *));

    for (int i = 0; i < glyfp->nverts; i++) {
        p    = calloc(1, sizeof(point));
        p->x = *lptr - 'R';
        lptr++;
        p->y = *lptr - 'R';
        lptr++;
        glyfp->verts[i] = p;
    }

    hershey_create_paths(glyfp);

    return glyfp;
}

void hershey_create_paths(hershey_glyph *glyfp) {
    path *tpath;
    int nthpoint, minx, miny, maxx, maxy;

    glyfp->paths                = malloc(64 * sizeof(path *));
    glyfp->npaths               = 0;

    tpath                       = calloc(1, sizeof(path));
    glyfp->paths[glyfp->npaths] = tpath;

    nthpoint                    = 0;
    miny                        = 0;
    maxy                        = 0;

    for (int i = 0; i < glyfp->nverts; i++) {
        if (glyfp->verts[i]->x == -50 && glyfp->verts[i]->y == 0)
            continue;
        if (glyfp->verts[i]->y > maxy)
            maxy = glyfp->verts[i]->y;
        if (glyfp->verts[i]->y < miny)
            miny = glyfp->verts[i]->y;
    }

    glyfp->extent_width  = glyfp->right - glyfp->left;
    glyfp->extent_height = maxy - miny;

    for (int i = 0; i < glyfp->nverts; i++) {




        if (glyfp->verts[i]->x == -50 && glyfp->verts[i]->y == 0) {
            glyfp->npaths++;
            tpath                       = malloc(sizeof(path));
            glyfp->paths[glyfp->npaths] = tpath;
            nthpoint                    = -1;
        } else {
            tpath->points[nthpoint].x =
                glyfp->verts[i]->x + glyfp->extent_width;
            tpath->points[nthpoint].y = glyfp->verts[i]->y;
            tpath->npoints++;
        }
        nthpoint++;
    }
    glyfp->npaths++;

#if 0
    dprintf("glyph %d: %d paths\n", glyfp->index, glyfp->npaths);
#endif
}

hershey_glyph *hershey_glyph_get_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index];
    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index, occidental->filename, occidental->nglyphs);
    return NULL;
}

path **hershey_glyph_get_paths_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        return occidental->glyphs[index]->paths;

    eprintf(
        "index %d out of bounds for font file %s, which has %d entries.\n",
        index, occidental->filename, occidental->nglyphs);
    return NULL;
}

void hershey_glyph_print_info_by_index(uint16_t index) {
    if (index < occidental->nglyphs)
        hershey_glyph_print_info(occidental->glyphs[index]);
    else
        eprintf(
            "index %d out of bounds for font file %s, which has %d entries.\n",
            index, occidental->filename, occidental->nglyphs);
}

void hershey_glyph_print_info(hershey_glyph *glyfp) {
    eprintf(" -- index %d\n", glyfp->index);
    eprintf(" -- %d vertices\n", glyfp->nverts);
    eprintf(" -- extents: %d x %d\n", glyfp->extent_width,
            glyfp->extent_height);
    eprintf(" -- left: %d right %d\n", glyfp->left, glyfp->right);
}

hershey_font *hershey_load_file(char *path) {
    hershey_font *font;
    hershey_glyph **glyfp;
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

    font           = calloc(1, sizeof(hershey_font));
    font->filename = strdup(path);
    font->glyphs   = calloc(alloc + 1, sizeof(hershey_glyph *));
    font->nglyphs  = 0;

    glyfp          = font->glyphs;

    while (getline(&line, &len, fp) != -1) {
        *glyfp = hershey_process_line(line, len);
        glyfp++;
        font->nglyphs++;
    }

    debugprintf("hershey_load_file(): %s: %d glyphs loaded\n", path,
                (int) (glyfp - font->glyphs));

    *glyfp = NULL;

    fclose(fp);

    if (line)
        free(line);

    return font;
}

path **hershey_render(char *text, int height) {
    path **ret, **retp;
    char *ltext, *ltextp;
    uint16_t *hina, *hinap; /* hershey index array */
    int npaths, xoff, width;
    scaler_state *scaler;
    hershey_glyph **glyfp, **glyfpp;

    ltext  = strdup(text);
    ltextp = ltext;

    hina   = calloc(strlen(ltext) + 1, sizeof(uint16_t));
    hinap  = hina;

    scaler = calloc(1, sizeof(scaler_state));

    scaler_init(scaler);
    scaler->preserve_aspect_ratio = SCALER_PRESERVE_X;

    scaler->x_offset              = 16;
    scaler->y_offset              = 16;
    scaler_set_in(scaler, 64, 64);

    scaler_set_out(scaler, height, height);

    glyfp  = calloc(strlen(ltext) + 1, sizeof(hershey_glyph *));
    glyfpp = glyfp;

    while (*ltextp != 0) {
        *hinap = *ltextp;
        if (*ltextp >= 0x41 && *ltextp <= 0x5a)
            *hinap += 0x17;
        else if (*ltextp >= 0x30 && *ltextp <= 0x40)
            *hinap += 0xcb;
        else if (*ltextp >= 0x61 && *ltextp <= 0x7a)
            *hinap += 0xa6;
        else
            *hinap = HERSHEY_SPACE;

        *glyfpp = (*hinap == HERSHEY_SPACE)
                      ? NULL
                      : occidental->glyphs[*hinap];
        glyfpp++;

        debugprintf(" 0x%04x (%c) == HINAP 0x%04x\n", *ltextp, *ltextp,
                    *hinap);

        ltextp++;
        hinap++;
    }

    *glyfpp = NULL;

    glyfpp  = glyfp;

    /* end of string as 0 is the small-font A in hershey */
    *hinap  = HERSHEY_END_OF_STRING;

    hinap   = hina;

    npaths  = 0;

    width   = 0;


    ltextp  = ltext;

    while (*ltextp != 0) {
        if (*glyfpp)
            hershey_glyph_print_info(*glyfpp);
        glyfpp++;
        ltextp++;
    }

    while (*hinap != HERSHEY_END_OF_STRING) {
        if (*hinap == HERSHEY_SPACE) {
            width += 32;
        } else {
            npaths += occidental->glyphs[*hinap]->npaths;
            width += occidental->glyphs[*hinap]->extent_width + 1;
        }
        hinap++;
    }

    eprintf("hershey_render(): \"%s\": %d paths, width %d\n", ltext,
            npaths, width);

    ret   = calloc(npaths + 1, sizeof(path *));
    retp  = ret;
    hinap = hina;

    xoff  = 0;

    while (*hinap != HERSHEY_END_OF_STRING) {
        if (*hinap == HERSHEY_SPACE) {
            xoff += 32;
        } else {
            for (int i = 0; i < occidental->glyphs[*hinap]->npaths;
                 i++) {
                *retp = calloc(1, sizeof(path));

                (*retp)->npoints =
                    occidental->glyphs[*hinap]->paths[i]->npoints;
                for (int j = 0; j < (*retp)->npoints; j++) {
                    (*retp)->points[j].x = occidental->glyphs[*hinap]
                                               ->paths[i]
                                               ->points[j]
                                               .x
                                           + xoff;
                    (*retp)->points[j].y = occidental->glyphs[*hinap]
                                               ->paths[i]
                                               ->points[j]
                                               .y;
                }
                xoff += occidental->glyphs[*hinap]->extent_width;
                retp++;
            }
        }
        hinap++;
    }

    /* 0x41-0x5a += 0x17 */
    /* 0x30-0x40 += 0xcb */
    /* 0x61-0x7a += 0xa6 */
    return ret;
}

void hershey_init(char *fontfile) {
    char *defaultfile = HERSHEY_DATA_DIR "occidental.hershey";

    if (fontfile)
        occidental = hershey_load_file(fontfile);
    else
        occidental = hershey_load_file(defaultfile);

    if (!occidental)
        exit(-1);
}
