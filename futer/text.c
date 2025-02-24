#include "futer.h"
#include "hershey.h"
#include "../os.h"
#include "../x11.h"

void futer_text_recalc(futer_text *ftp, futer_window *fwp) {
    futer_size *extents;
    futer_polyline **rendered, **p;
    uint32_t mask, values[4];
    int16_t x, y;

    C();

    ftp->pens[5] = fwp->screen->palette->pen(FUTER_WHITE, 1);
    ftp->pens[7] = fwp->screen->palette->pen(FUTER_GRAY, 1);

    mask = XCB_GC_LINE_STYLE | XCB_GC_DASH_OFFSET | XCB_GC_DASH_LIST;

    values[0] = XCB_LINE_STYLE_ON_OFF_DASH;
    values[1] = (uint32_t) 3;
    values[2] = (uint32_t) 8;
    values[3] = 0;


    xcb_change_gc(fwp->screen->xcb_conn, ftp->pens[7], mask, values);

    extents = futer_render_text_hershey_get_extents(ftp->string, 100);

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

    rendered = futer_render_text_hershey(ftp->string, &ftp->pens[5],
                                         100, x, y);

    if (!rendered)
        NOPE("got NULL for text polyline");

    p = rendered;
    while (*p)
        p++;

    futer_drawinfo_reallocate_primitives(ftp->_drawinfo, p - rendered);

#define DEBUG_BOUNDING_BOX
#ifdef DEBUG_BOUNDING_BOX

    dprintf(D_MISC "align %d valign %d\n", ftp->align, ftp->valign);

    p  = (futer_polyline **) futer_next_primitive(ftp->_drawinfo);
    *p = futer_polyline_new(5);

    (*p)->pen = &ftp->pens[7];

    futer_polyline_add_point(*p, 0, 0);
    futer_polyline_add_point(*p, 0, ftp->size->height);
    futer_polyline_add_point(*p, ftp->size->width, ftp->size->height);
    futer_polyline_add_point(*p, ftp->size->width, 0);
    futer_polyline_add_point(*p, 0, 0);
#endif

    while (*rendered) {
        p  = (futer_polyline **) futer_next_primitive(ftp->_drawinfo);
        *p = *rendered++;
    }

    ftp->state->draw = FUTER_S_ALL_GOOD;
}

futer_text *futer_text_create(char *str) {
    futer_text *ftp;

    calloc_and_check(ftp, 1, sizeof(futer_text));

    ONE_OF_FUTYPE(ftp, FUTYPE_TEXT);

    futer_drawable_init((futer_drawable *) ftp,
                        futer_text_get_drawinfo);

    calloc_and_check(ftp->lbreaks, 1, sizeof(char *));
    ftp->albreaks = 1;

    if (str)
        futer_text_set_string(ftp, futer_string_new(str));

    return ftp;
}

futer_drawinfo *futer_text_get_drawinfo(futer_drawable *p,
                                        futer_window *win) {
    futer_text *ftp;

    FUCHECK(p, FUTYPE_TEXT);

    ftp = (futer_text *) p;

    if (ftp->state->error) {
        dprintf(D_WTF "futer_text in error state");
        return NULL;
    }

    if (ftp->state->draw >= FUTER_S_NEED_RECONF)
        futer_text_recalc(ftp, win);

    return ftp->_drawinfo;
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
