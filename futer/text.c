#include "futer.h"
#include "hershey.h"
#include "font.h"
#include "fucros.h"
#include "os.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"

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

void futer_text_make_fit(futer_text *ftp, futer_size_t *bbox) {
    futer_string *substr;
    futer_size_t *extents;
    size_t lotto;
    char *giveupp, *substrp, *og_substrp, *scanp;

#if 0
    extents = futer_render_text_get_extents(
        ftp->string, ftp->style->font, ftp->scale);
#endif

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
#if 0
        if (!giveupp)
            break;
        else
            extents = futer_render_text_get_extents(
                substr, ftp->style->font, ftp->scale);
#endif
    };
    if (substr)
        futer_string_destroy(substr);
}

void futer_text_recalc(void *p) {
    futer_text *ftp;
    futer_extents *subextents, *prevextents;
    futer_position_t *pp;
    futer_copyarea *cap;
    futer_primitives *renderedp;
    uint32_t mask, values[4];
    uint16_t pixmapw, pixmaph;
    int16_t x, y, lineheight;

    _p_to_ftp;

    prevextents = futer_extents_new();
    memcpy(prevextents, ftp->extents, sizeof(futer_extents));

    if (!ftp->string)
        return;

    if (!ftp->pens[5]) {
        ftp->pens[5] = futer->screen->palette->pen(FUTER_WHITE, 1);
        ftp->pens[7] = futer->screen->palette->pen(FUTER_GRAY, 1);

        mask =
            XCB_GC_LINE_STYLE | XCB_GC_DASH_OFFSET | XCB_GC_DASH_LIST;

        values[0] = XCB_LINE_STYLE_ON_OFF_DASH;
        values[1] = (uint32_t) 3;
        values[2] = (uint32_t) 8;
        values[3] = 0;

        xcb_change_gc(futer->screen->xcb_conn, ftp->pens[7], mask,
                      values);
    }

    futer_text_alloc_substrings(ftp);

    futer_text_make_fit(ftp, ftp->size);

    subextents = futer_render_text_get_real_extents(
        ftp->substrings[0], ftp->style->font, ftp->scale);

    memcpy(ftp->extents, subextents, sizeof(futer_extents));
    free(subextents);

    lineheight =
        ftp->style->font->lineheight * ftp->scale / FUTER_BASE_SCALE;

    if (ftp->nsubstrings > 1) {
        for (int i = 1; i < ftp->nsubstrings - 1; i++) {
            subextents = futer_render_text_get_real_extents(
                ftp->substrings[i], ftp->style->font, ftp->scale);
            if (subextents->left < ftp->extents->left)
                ftp->extents->left = subextents->left;
            if (subextents->right > ftp->extents->right)
                ftp->extents->right = subextents->right;
            ftp->extents->down += lineheight;
            free(subextents);
        }
    }

#if 0
    if (ftp->nsubstrings > 1) {
        subextents = futer_render_text_get_real_extents(
            ftp->substrings[ftp->nsubstrings - 1], ftp->style->font,
            ftp->scale);
        ftp->extents->down += subextents->down;
        free(subextents);
    }
    dprintf(D_PLZ "up %d down %d left %d right %d\n", ftp->extents->up,
            ftp->extents->down, ftp->extents->left,
            ftp->extents->right);
#endif

    switch (ftp->align) {
    case FUTER_ALIGN_LEFT:
        x = EM16IFY(ftp->style, padding);
        break;
    case FUTER_ALIGN_RIGHT:
        x = ftp->size->width - ftp->extents->right
            - EM16IFY(ftp->style, padding);
        break;
    case FUTER_ALIGN_CENTER:
        x = (ftp->size->width / 2)
            - ((ftp->extents->right - ftp->extents->left) / 2);
        break;
    }

    switch (ftp->valign) {
    case FUTER_VALIGN_TOP:
        y = EM16IFY(ftp->style, padding) - ftp->extents->up;
        break;
    case FUTER_VALIGN_CENTER:
        y = (ftp->size->height / 2)
            - ((ftp->extents->down - ftp->extents->up) / 2);
        break;
    case FUTER_VALIGN_BOTTOM:
        y = ftp->size->height - ftp->extents->down
            - EM16IFY(ftp->style, padding);
        break;
    }

    futer_primitives_clear(ftp->_drawinfo->primitives);

    for (int i = 0; i < ftp->nsubstrings; i++) {
        renderedp =
            futer_render_text(ftp->substrings[i], ftp->style->font,
                              &ftp->pens[5], ftp->scale, x, y);

        y += lineheight;

        for (int j = 0; j < renderedp->nprimitives; j++) {
            futer_drawinfo_add_primitive(ftp->_drawinfo,
                                         renderedp->primitives[j]);
        }

        futer_primitives_destroy(renderedp);
    }


#undef DEBUG_BOUNDING_BOX
#ifdef DEBUG_BOUNDING_BOX

    plp      = futer_polyline_new(5);

    plp->pen = &ftp->pens[7];

    futer_polyline_add_point(plp, 0, 0);
    futer_polyline_add_point(plp, 0, ftp->size->height - 1);
    futer_polyline_add_point(plp, ftp->size->width - 1,
                             ftp->size->height - 1);
    futer_polyline_add_point(plp, ftp->size->width - 1, 0);
    futer_polyline_add_point(plp, 0, 0);

    futer_drawinfo_add_primitive(ftp->_drawinfo,
                                 (futer_primitive *) plp);

#endif

    if (1 || memcmp(prevextents, ftp->extents, sizeof(futer_extents))) {
        if (ftp->_drawinfo->xcb_drawable)
            futer_destroy_pixmap(ftp->_drawinfo->xcb_drawable);

        if ((ftp->extents->right - ftp->extents->left) * 2
            > ftp->size->width)
            pixmapw = (ftp->extents->right - ftp->extents->left) * 2;
        else
            pixmapw = ftp->size->width;

        if ((ftp->extents->down - ftp->extents->up) * 2
            > ftp->size->height)
            pixmaph = (ftp->extents->down - ftp->extents->up) * 2;
        else
            pixmaph = ftp->size->height;

        ftp->_drawinfo->xcb_drawable =
            futer_create_pixmap(pixmapw, pixmaph);
    } else {
        dprintf(D_PLZ "%s: recycling xcb_drawable\n", FUPR(ftp));
        futer_clear_xcb_drawable((futer_drawable *) ftp,
                                 ftp->_drawinfo->xcb_drawable);
    }

    futer_draw_one_on_xcb_drawable((futer_drawable *) ftp,
                                   ftp->_drawinfo->xcb_drawable,
                                   futer->zero_position);

    futer_primitives_clear(ftp->_drawinfo->primitives);

    cap = futer_copyarea_new(0, 0);

    futer_primitives_add(ftp->_drawinfo->primitives,
                         (futer_primitive *) cap);

    ftp->_drawinfo->flags =
        FUTER_DRAWINFO_CLEAR | FUTER_DRAWINFO_NO_BACK_BUFFER;

    ftp->state->draw |= FUTER_S_NEED_REDRAW;
}

futer_text *futer_text_create(char *str) {
    futer_text *ftp;
    futer_string *fsp;

    calloc_and_check(ftp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(ftp, FUTYPE_TEXT);

    futer_drawable_init((futer_drawable *) ftp, futer_drawable_refresh,
                        futer_text_recalc, futer_drawable_draw);

    futer_text_alloc_substrings(ftp);

    calloc_and_check(ftp->lbreaks, 1, sizeof(char *));
    ftp->albreaks   = 1;

    ftp->extents    = futer_extents_new();

    ftp->set_align  = futer_text_set_align;
    ftp->set_valign = futer_text_set_valign;
    ftp->set_string = futer_text_set_string;

    if (str) {
        fsp = futer_string_new(str);
        ftp->set_string(ftp, fsp);
        futer_string_destroy(fsp);
    }

    return ftp;
}

void futer_text_add_lbreak(void *p, char *brk) {
    futer_text *ftp;

    _p_to_ftp;

    if (ftp->albreaks == ftp->nlbreaks)
        reallocarray_and_check(ftp->lbreaks, (ftp->albreaks *= 2),
                               sizeof(char *));

    ftp->lbreaks[ftp->nlbreaks] = brk;
    ftp->nlbreaks++;
}

void futer_text_set_align(void *p, futer_align_enum align) {
    futer_text *ftp;

    _p_to_ftp;

    ftp->align = align;
}

void futer_text_set_valign(void *p, futer_valign_enum valign) {
    futer_text *ftp;

    _p_to_ftp;

    ftp->valign = valign;
}

void futer_text_set_string(void *p, futer_string *fsp) {
    futer_text *ftp;
    futer_event *fep;

    _p_to_ftp;

    FUCHECK(fsp, FUTYPE_STRING);

    if (ftp->string)
        futer_string_destroy(ftp->string);

    ftp->string = futer_string_copy(fsp);

    ftp->state->draw |= FUTER_S_NEED_RECALC;

    fep         = futer_event_new(FUTER_E_REFRESH_REQUEST);
    fep->target = (futer_drawable *) ftp;
    futer_event_add(fep, p);
}
