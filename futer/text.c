#include "futer.h"
#include "hershey.h"
#include "font.h"
#include "fucros.h"
#include "os.h"
#include "drawinfo.h"
#include "event.h"
#include "xcb.h"
#include "gfxbuf.h"

static void futer_text_alloc_substrings(futer_text *ftp) {
    if (ftp->nsubstrings)
        for (int i = 0; i < ftp->nsubstrings; i++)
            futer_string_destroy(ftp->substrings[i]);

    if (ftp->substrings) free(ftp->substrings);

    calloc_and_check(ftp->substrings, 8, sizeof(futer_string_t *));
    ftp->asubstrings = 8;
    ftp->nsubstrings = 0;
}

void futer_text_recalc(void *p) {
    futer_text *ftp;
    futer_extents *subextents, *prevextents;
    futer_copyarea_t *cap;
    futer_primitives_t *renderedp, *textp;
    uint16_t pixmapw, pixmaph;
    int16_t x, y, lineheight;

    _p_to_ftp;

#if 0
    prevextents = futer_extents_new();
    memcpy(prevextents, ftp->extents, sizeof(futer_extents));

    if (!ftp->string) return;

    futer_text_alloc_substrings(ftp);

    ftp->substrings[0] = ftp->string;

    subextents         = futer_render_text_get_real_extents(
        ftp->substrings[0], ftp->style->font, ftp->scale
    );

    memcpy(ftp->extents, subextents, sizeof(futer_extents));
    free(subextents);

    lineheight =
        ftp->style->font->lineheight * ftp->scale / FUTER_BASE_SCALE;

    if (ftp->nsubstrings > 1) {
        for (int i = 1; i < ftp->nsubstrings - 1; i++) {
            subextents = futer_render_text_get_real_extents(
                ftp->substrings[i], ftp->style->font, ftp->scale
            );
            if (subextents->left < ftp->extents->left)
                ftp->extents->left = subextents->left;
            if (subextents->right > ftp->extents->right)
                ftp->extents->right = subextents->right;
            ftp->extents->down += lineheight;
            free(subextents);
        }
    }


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
        renderedp = futer_render_text(
            ftp->substrings[i],
            ftp->style->font,
            &futer_gimme_pen(FUTER_COLPURP_TEXTFG, ftp)[1],
            ftp->scale,
            x,
            y
        );

        y += lineheight;

        for (int j = 0; j < renderedp->nprimitives; j++) {
            futer_drawinfo_add_primitive(
                ftp->_drawinfo, renderedp->primitives[j]
            );
        }

        futer_primitives_destroy(renderedp);
    }


#if 0
#ifndef FUTER_DEBUG_BOUNDING_BOX
    {
        uint32_t mask, values[4], rgb;
        static futer_pen_t *bbpen;
        futer_polyline *plp;

        if (!bbpen) {
            calloc_and_check(bbpen, 1, sizeof(futer_pen_t));
            *bbpen = futer_get_xcb_id(ftp, FUTER_XI_PEN_GC);

            rgb    = futer_gimme_palette_rgb(248);

            mask   = XCB_GC_FOREGROUND | XCB_GC_LINE_STYLE
                   | XCB_GC_DASH_OFFSET | XCB_GC_DASH_LIST;

            values[0] = rgb;
            values[1] = XCB_LINE_STYLE_ON_OFF_DASH;
            values[2] = (uint32_t) 3;
            values[3] = (uint32_t) 8;

            xcb_create_gc(
                futer->screen->xcb_conn,
                *bbpen,
                ftp->front,
                mask,
                values
            );
        }

        plp      = futer_polyline_new(5);

        plp->pen = bbpen;

        futer_polyline_add_point(plp, 0, 0);
        futer_polyline_add_point(plp, 0, ftp->size->height - 1);
        futer_polyline_add_point(
            plp, ftp->size->width - 1, ftp->size->height - 1
        );
        futer_polyline_add_point(plp, ftp->size->width - 1, 0);
        futer_polyline_add_point(plp, 0, 0);

        futer_drawinfo_add_primitive(
            ftp->_drawinfo, (futer_primitive *) plp
        );
    }
#endif
#endif

#if 0
    if (1 || memcmp(prevextents, ftp->extents, sizeof(futer_extents))) {
        if (ftp->front) ftp->front->v->destroy(ftp->front);

        if ((ftp->extents->right - ftp->extents->left) * 2
            > ftp->size->width)
            pixmapw = (ftp->extents->right - ftp->extents->left) * 2;
        else pixmapw = ftp->size->width;

        if ((ftp->extents->down - ftp->extents->up) * 2
            > ftp->size->height)
            pixmaph = (ftp->extents->down - ftp->extents->up) * 2;
        else pixmaph = ftp->size->height;

        ftp->front = futer_gfxbuf_new(
            ftp,
            pixmapw,
            pixmaph,
            _root_bpp_t,
            FUTER_GFXBUF_XCB,
            FUTER_GFXBUF_PURPOSE_FRONT
        );
    } else {
        debugprintf(D_PLZ "%s: recycling xcb_drawable\n", FUPR(ftp));
        ftp->front->v->clear(ftp->front);
    }


    futer_draw_one_on_xcb_drawable(
        (futer_drawable_t *) ftp, ftp->front, futer->zero_position
    );

    futer_primitives_clear(ftp->_drawinfo->primitives);

    cap = futer_copyarea_new(
        0, 0, 0, 0, ftp->size->width, ftp->size->height, ftp->front
    );

    futer_primitives_add(
        ftp->_drawinfo->primitives, (futer_primitive *) cap
    );
#endif

    futer_primitives_clear(ftp->_drawinfo->primitives);

    textp = futer_render_text_better(
        ftp->string,
        ftp->style->font,
        futer_gimme_rgb(FUTER_COLPURP_TEXTFG, ftp),
        1,
        ftp->xmogp
    );

    futer_drawinfo_add_primitives(ftp->_drawinfo, textp);

    ftp->d.xmog_add(
        ftp,
        futer_transmogrifier_args_new(
            FUTER_TRANSMOGRIFIER_SCALE,
            (futer_transmogrifier_arg_t) (int32_t) 0x40,
            (futer_transmogrifier_arg_t) (int32_t) 0x100
        )
    );
    ftp->d.xmog_run(ftp);
    ftp->d.xmog_del(ftp, NULL);

    /*    futer_primitives_empty(textp); */

    ftp->_drawinfo->flags =
        FUTER_DRAWINFO_CLEAR | FUTER_DRAWINFO_NO_BACK_BUFFER;

    ftp->state->draw |= FUTER_S_MUST_REDRAW;
}

futer_text *futer_text_create(char *str) {
    futer_text *ftp;
    futer_string_t *fsp;

    calloc_and_check(ftp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(ftp, FUTYPE_TEXT);

    ftp->traits = FUTER_TRAIT_DISPLAY_TEXT;

    futer_drawable_init(ftp);

    ftp->d.recalc      = futer_text_recalc;

    ftp->_drawinfo->bg = futer_gimme_rgb(FUTER_COLPURP_TEXTBG, ftp);

    ftp->extents       = futer_extents_new();

    ftp->set_align     = futer_text_set_align;
    ftp->set_valign    = futer_text_set_valign;
    ftp->set_string    = futer_text_set_string;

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
        reallocarray_and_check(
            ftp->lbreaks, (ftp->albreaks *= 2), sizeof(char *)
        );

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

void futer_text_set_string(void *p, futer_string_t *fsp) {
    futer_text *ftp;

    _p_to_ftp;

    FUCHECK(fsp, FUTYPE_STRING);

    ftp->string = fsp;

    ftp->state->draw |= FUTER_S_MUST_UPDATE;
}
