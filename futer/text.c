#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

#include "drawinfo.h"
#include "event.h"

static void futer_text_alloc_substrings(futer_text *ftp) {
    if (ftp->nsubstrings)
        for (int i = 0; i < ftp->nsubstrings; i++)
            futer_string_destroy(ftp->substrings[i]);

    if (ftp->substrings)
        free(ftp->substrings);

    calloc_and_check(ftp->substrings, 8, sizeof(futer_string *));
    ftp->asubstrings = 8;
    ftp->nsubstrings = 0;
}

void futer_text_make_fit(futer_text *ftp, futer_size *bbox) {
    futer_string *substr, *ogstr;
    futer_size *extents;
    size_t lotto;
    char *giveupp, *substrp, *og_substrp, *scanp;

    extents = futer_render_text_get_extents(
        ftp->string, ftp->style->font, ftp->scale);

    if (extents->width < bbox->width) {
        ftp->substrings[0] = futer_string_copy(ftp->string);
        ftp->nsubstrings   = 1;
        free(extents);
        return;
    }

    substr = futer_string_copy(ftp->string);

    while (1) {
        if (extents->width >= bbox->width) {
            lotto = ((substr->len * 64)
                     / ((extents->width * 64) / bbox->width));
            free(extents);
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
            free(extents);
            substrp = strdup(substr->bytes);
            futer_string_destroy(substr);
            giveupp = NULL;
        }
        /* for free() later on */
        og_substrp = substrp;

        while (*substrp == ' ' || *substrp == '\n' || *substrp == '\t'
               || *substrp == '\n')
            substrp++;

#if 0
	futer_string_destroy(substr);
#endif

        substr = futer_string_new(scanp);

        if (ftp->nsubstrings == ftp->asubstrings)
            reallocarray_and_check(ftp->substrings,
                                   (ftp->asubstrings *= 2),
                                   sizeof(futer_string *));
        ftp->substrings[ftp->nsubstrings] = futer_string_new(substrp);
        ftp->nsubstrings++;

        free(og_substrp);

        if (!giveupp)
            break;
        else
            extents = futer_render_text_get_extents(
                substr, ftp->style->font, ftp->scale);
    };
    if (substr)
        futer_string_destroy(substr);
}

void futer_text_recalc(futer_text *ftp) {
    futer_size *extents, *subextents;
    futer_polyline *p;
    futer_primitives *renderedp;
    uint32_t mask, values[4];
    int16_t x, y, yoff;

    C();

    if (!ftp->pens[5]) {
        ftp->pens[5] =
            ftp->window->screen->palette->pen(FUTER_WHITE, 1);
        ftp->pens[7] = ftp->window->screen->palette->pen(FUTER_GRAY, 1);

        mask =
            XCB_GC_LINE_STYLE | XCB_GC_DASH_OFFSET | XCB_GC_DASH_LIST;

        values[0] = XCB_LINE_STYLE_ON_OFF_DASH;
        values[1] = (uint32_t) 3;
        values[2] = (uint32_t) 8;
        values[3] = 0;

        xcb_change_gc(ftp->window->screen->xcb_conn, ftp->pens[7], mask,
                      values);
    }

    futer_text_alloc_substrings(ftp);

    futer_text_make_fit(ftp, ftp->size);

    yoff    = 0;

    extents = futer_size_new(0, 0);

    for (int i = 0; i < ftp->nsubstrings; i++) {
        subextents = futer_render_text_get_extents(
            ftp->substrings[i], ftp->style->font, ftp->scale);
        if (subextents->width > extents->width)
            extents->width = subextents->width;
        extents->height = subextents->height;
        free(subextents);
    }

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

    futer_primitives_clear(ftp->_drawinfo->primitives);

    for (int i = 0; i < ftp->nsubstrings; i++) {
        renderedp = futer_render_text(
            ftp->substrings[i], ftp->style->font, &ftp->pens[5],
            ftp->scale, x,
            y + i * (32 * ftp->scale / FUTER_BASE_SCALE));

        for (int j = 0; j < renderedp->nprimitives; j++) {
            futer_drawinfo_add_primitive(ftp->_drawinfo,
                                         renderedp->primitives[j]);
        }

        futer_primitives_destroy(renderedp);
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

    ftp->_drawinfo->flags = FUTER_DRAWINFO_CLEAR;

    ftp->state->draw      = FUTER_S_NEED_REDRAW;

    free(extents);
}

futer_text *futer_text_create(char *str) {
    futer_text *ftp;
    futer_string *fsp;

    calloc_and_check(ftp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(ftp, FUTYPE_TEXT);

    futer_drawable_init((futer_drawable *) ftp, futer_text_refresh);

    futer_text_alloc_substrings(ftp);

    calloc_and_check(ftp->lbreaks, 1, sizeof(char *));
    ftp->albreaks = 1;

    if (str) {
        fsp = futer_string_new(str);
        futer_text_set_string(ftp, fsp);
        futer_string_destroy(fsp);
    }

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

    if (ftp->state->draw >= FUTER_S_NEED_RECALC)
        futer_text_recalc(ftp);
}

void futer_text_add_lbreak(futer_text *ftp, char *brk) {
    if (ftp->albreaks == ftp->nlbreaks)
        reallocarray_and_check(ftp->lbreaks, (ftp->albreaks *= 2),
                               sizeof(char *));

    ftp->lbreaks[ftp->nlbreaks] = brk;
    ftp->nlbreaks++;
}

void futer_text_set_align(futer_text *ftp, align align) {
    FUCHECK(ftp, FUTYPE_TEXT);

    ftp->align = align;
}

void futer_text_set_valign(futer_text *ftp, valign valign) {
    FUCHECK(ftp, FUTYPE_TEXT);

    ftp->valign = valign;
}

void futer_text_set_string(futer_text *ftp, futer_string *fsp) {
    futer_event *fep;
    FUCHECK(ftp, FUTYPE_TEXT);
    FUCHECK(fsp, FUTYPE_STRING);

    ftp->string      = futer_string_copy(fsp);

    ftp->state->draw = FUTER_S_NEED_RECALC;

    fep              = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->sender      = (futer_drawable *) ftp;
    futer_event_add(fep);
}

void futer_text_set_style(futer_text *ftp, futer_style *fsp) {
    FUCHECK(ftp, FUTYPE_TEXT);
    FUCHECK(fsp, FUTYPE_STYLE);

    if (ftp->style == futer_get_default_style())
        ftp->style = futer_style_new(fsp);
    else
        futer_style_copy_values(ftp->style, fsp);
}
