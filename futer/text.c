#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

#include "drawinfo.h"

static void futer_text_alloc_substrings(futer_text *ftp) {
    if (ftp->nsubstrings)
        for (int i = 0; i < ftp->nsubstrings; i++)
            free(ftp->substrings[i]);
    if (ftp->substrings)
        free(ftp->substrings);

    calloc_and_check(ftp->substrings, 8, sizeof(futer_string *));
    ftp->asubstrings = 8;
    ftp->nsubstrings = 0;
}

void futer_text_make_fit(futer_text *ftp, futer_size *bbox) {
    futer_string *substr;
    futer_size *extents;
    size_t lotto;
    char *giveupp, *substrp, *og_substrp, *scanp;

    extents = futer_render_text_hershey_get_extents(ftp->string, 100);

    if (extents->width < bbox->width)
        goto out;

    substr = ftp->string;

    while (1) {
        if (extents->width >= bbox->width) {
            lotto   = ((substr->len * 64)
                     / ((extents->width * 64) / bbox->width));

            scanp   = &substr->bytes[lotto];

            giveupp = &substr->bytes[lotto / 2];

            while (*scanp != ' ' && *scanp != '\n' && *scanp != '\t'
                   && *scanp != '\n') {
                scanp--;
                if (scanp <= giveupp) { /* give up at halfway */
                    scanp = &substr->bytes[lotto];
                    break;
                }
            }
            substrp = strndup(substr->bytes, scanp - substr->bytes);
        } else {
            substrp = substr->bytes;
            giveupp = NULL;
        }
        /* for free() later on */
        og_substrp = substrp;

        while (*substrp == ' ' || *substrp == '\n' || *substrp == '\t'
               || *substrp == '\n')
            substrp++;

        if (substr != ftp->string)
            futer_string_stroy(substr);

        substr = futer_string_new(scanp);

        if (ftp->nsubstrings == ftp->asubstrings)
            reallocarray_and_check(ftp->substrings,
                                   (ftp->asubstrings *= 2),
                                   sizeof(futer_string *));
        ftp->substrings[ftp->nsubstrings] = futer_string_new(substrp);
        ftp->nsubstrings++;

        // free(og_substrp);

        extents = futer_render_text_hershey_get_extents(substr, 100);

        if (!giveupp)
            break;
    };

out:
    free(extents);
    return;
}

void futer_text_recalc(futer_text *ftp) {
    futer_size *extents;
    futer_polyline *p;
    futer_primitives *renderedp;
    uint32_t mask, values[4];
    int16_t x, y, yoff;

    C();

    ftp->pens[5] = ftp->window->screen->palette->pen(FUTER_WHITE, 1);
    ftp->pens[7] = ftp->window->screen->palette->pen(FUTER_GRAY, 1);

    mask = XCB_GC_LINE_STYLE | XCB_GC_DASH_OFFSET | XCB_GC_DASH_LIST;

    values[0] = XCB_LINE_STYLE_ON_OFF_DASH;
    values[1] = (uint32_t) 3;
    values[2] = (uint32_t) 8;
    values[3] = 0;

    xcb_change_gc(ftp->window->screen->xcb_conn, ftp->pens[7], mask,
                  values);

    futer_text_make_fit(ftp, ftp->size);

    yoff = 0;

    if (ftp->nsubstrings) {
        futer_size *subextents;
        extents = futer_size_new(0, 0);
        for (int i = 0; i < ftp->nsubstrings; i++) {
            subextents = futer_render_text_hershey_get_extents(
                ftp->substrings[i], 100);
            if (subextents->width > extents->width)
                extents->width = subextents->width;
            if (subextents->height > extents->height)
                extents->height = subextents->height;
        }
    } else
        extents =
            futer_render_text_hershey_get_extents(ftp->string, 100);

    switch (ftp->align) {
    case FUTER_ALIGN_LEFT:
        x = 0;
        break;
    case FUTER_ALIGN_RIGHT:
        x = ftp->size->width - extents->width - ftp->style->padding;
        break;
    case FUTER_ALIGN_CENTER:
        x = (ftp->size->width / 2) - (extents->width / 2);
        break;
    }

    switch (ftp->valign) {
    case FUTER_VALIGN_TOP:
        y = extents->height;
        break;
    case FUTER_VALIGN_CENTER:
        y = (ftp->size->height / 2) - (extents->height / 2);
        break;
    case FUTER_VALIGN_BOTTOM:
        y = ftp->size->height - ftp->style->padding;
        break;
    }

    if (ftp->nsubstrings) {
        for (int i = 0; i < ftp->nsubstrings; i++) {
            renderedp = futer_render_text_hershey(
                ftp->substrings[i], &ftp->pens[5], 100, x, y + i * 32);

            for (int j = 0; j < renderedp->nprimitives; j++) {
                futer_drawinfo_add_primitive(ftp->_drawinfo,
                                             renderedp->primitives[j]);
            }
        }

    } else {
        renderedp = futer_render_text_hershey(ftp->string,
                                              &ftp->pens[5], 100, x, y);

        for (int j = 0; j < renderedp->nprimitives; j++) {
            futer_drawinfo_add_primitive(ftp->_drawinfo,
                                         renderedp->primitives[j]);
        }
    }

#define DEBUG_BOUNDING_BOX
#ifdef DEBUG_BOUNDING_BOX

    dprintf(D_MISC "align %d valign %d\n", ftp->align, ftp->valign);

    p      = futer_polyline_new(5);

    p->pen = &ftp->pens[7];

    futer_polyline_add_point(p, 0, 0);
    futer_polyline_add_point(p, 0, ftp->size->height);
    futer_polyline_add_point(p, ftp->size->width, ftp->size->height);
    futer_polyline_add_point(p, ftp->size->width, 0);
    futer_polyline_add_point(p, 0, 0);

    futer_drawinfo_add_primitive(ftp->_drawinfo, (futer_primitive *) p);

#endif

    ftp->state->draw = FUTER_S_ALL_GOOD;
}

futer_text *futer_text_create(char *str) {
    futer_text *ftp;

    calloc_and_check(ftp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(ftp, FUTYPE_TEXT);

    futer_drawable_init((futer_drawable *) ftp, futer_text_refresh);

    futer_text_alloc_substrings(ftp);

    calloc_and_check(ftp->lbreaks, 1, sizeof(char *));
    ftp->albreaks = 1;

    if (str)
        futer_text_set_string(ftp, futer_string_new(str));

    return ftp;
}

void futer_text_refresh(futer_drawable *p) {
    futer_text *ftp;

    FUCHECK(p, FUTYPE_TEXT);

    ftp = (futer_text *) p;

    if (ftp->state->error) {
        dprintf(D_WTF "futer_text in error state");
        return;
    }

    if (ftp->state->draw >= FUTER_S_NEED_RECONF)
        futer_text_recalc(ftp);
}

void futer_text_add_lbreak(futer_text *ftp, char *brk) {
    if (ftp->albreaks == ftp->nlbreaks)
        reallocarray_and_check(ftp->lbreaks, (ftp->albreaks *= 2),
                               sizeof(char *));

    ftp->lbreaks[ftp->nlbreaks] = brk;
    ftp->nlbreaks++;
}

void futer_text_set_string(futer_text *ftp, futer_string *fsp) {
    FUCHECK(fsp, FUTYPE_STRING);

    ftp->string = futer_string_copy(fsp);
}

void futer_text_set_align(futer_text *ftp, align align) {
    FUCHECK(ftp, FUTYPE_TEXT);

    ftp->align = align;
}

void futer_text_set_valign(futer_text *ftp, valign valign) {
    FUCHECK(ftp, FUTYPE_TEXT);

    ftp->valign = valign;
}
