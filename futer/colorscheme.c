#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "xcb.h"

void futer_color_scheme_init(void) {
    futer->color_scheme = futer_create_default_color_scheme();

    for (int i = 0; i < FUTER_NCOLPURPS; i++)
        futer_gimme_pen(i, NULL);
}

futer_color_scheme_t *futer_create_default_color_scheme(void) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(
        schemep->entries,
        FUTER_NCOLPURPS,
        sizeof(futer_palette_entry_t *)
    );
    schemep->aentries = FUTER_NCOLPURPS;

    futer_color_scheme_add(schemep, FUTER_COLPURP_BG, 17);
    futer_color_scheme_add(schemep, FUTER_COLPURP_FG, 51);

    futer_color_scheme_add(schemep, FUTER_COLPURP_EMPHASIS, 255);

    futer_color_scheme_add(schemep, FUTER_COLPURP_TEXTBG, FUTER_WHITE);
    futer_color_scheme_add(schemep, FUTER_COLPURP_TEXTFG, FUTER_BLACK);

    futer_color_scheme_add(schemep, FUTER_COLPURP_TOPLEFT, 248);
    futer_color_scheme_add(schemep, FUTER_COLPURP_BOTTOMRIGHT, 238);

    futer_color_scheme_add(schemep, FUTER_COLPURP_SUCCESS, FUTER_GREEN);
    futer_color_scheme_add(schemep, FUTER_COLPURP_FAILURE, FUTER_RED);

    return schemep;
}

void futer_color_scheme_add(
    futer_color_scheme_t *schemep, futer_color_purpose_enum purp,
    futer_palette_index_t paletteindex
) {
    FUCHECK(schemep, FUTYPE_COLORSCHEME);

    if (paletteindex > FUTER_PALETTE_COLOURS)
        NOPE(
            "palette has %d colours, %d requested",
            FUTER_PALETTE_COLOURS,
            paletteindex
        );

    if (purp > schemep->aentries)
        NOPE(
            "color scheme has %d allocated, purp %d",
            schemep->aentries,
            purp
        );

    if (!schemep->entries[purp]) schemep->nentries++;

    schemep->entries[purp] = futer_palette_get_entry_by_index(
        futer->screen->palette, paletteindex
    );
}

futer_color_scheme_t *futer_color_scheme_new(void) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(
        schemep->entries,
        FUTER_NCOLPURPS,
        sizeof(futer_palette_entry_t *)
    );

    schemep->aentries = FUTER_NCOLPURPS;

    return schemep;
}

futer_color_scheme_t *
futer_color_scheme_copy(futer_color_scheme_t *srcschemep) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(
        schemep->entries,
        FUTER_NCOLPURPS,
        sizeof(futer_palette_entry_t *)
    );

    for (int i = 0; i < FUTER_NCOLPURPS; i++)
        schemep->entries[i] = srcschemep->entries[i];

    schemep->aentries = schemep->nentries = FUTER_NCOLPURPS;

    return schemep;
}

xcb_gcontext_t *
futer_gimme_pen(futer_color_purpose_enum purpose, void *p) {
    futer_drawable_t *fdp;

#if 0
    if (p) {
        FUCHECK_DRAWABLE(p);
        _p_to_fdp;

        if (!fdp->style)
            debugprintf(D_ERR "drawable has no style\n");
        else if (!fdp->style->color_scheme)
            debugprintf(D_ERR "drawable style has no color scheme\n");
        else if (!fdp->style->color_scheme->entries[purpose])
            debugprintf(D_ERR "color scheme has no entry for %d\n",
                        purpose);
        else
            return fdp->style->color_scheme->entries[purpose]->gc;
    }
#endif

    if (!futer->color_scheme || !futer->color_scheme->entries[purpose])
        NOPE("default color scheme broken");

    if (purpose > FUTER_NCOLPURPS)
        NOPE("futer_gimme_pen(): purpose > NCOLPURPS");

    return futer_palette_check_gcs(futer->color_scheme->entries[purpose]
    )
        ->gc;
}

uint32_t futer_gimme_rgb(futer_color_purpose_enum purpose, void *p) {
    if (!futer->color_scheme || !futer->color_scheme->entries[purpose])
        NOPE("default color scheme broken");

    if (purpose > FUTER_NCOLPURPS)
        NOPE("futer_gimme_rgb(): purpose > NCOLPURPS");

    return futer_palette_check_gcs(futer->color_scheme->entries[purpose]
    )
        ->rgb;
}
