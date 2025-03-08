#include "futer.h"
#include "futypes.h"
#include "fucros.h"
#include "xcb.h"

futer_color_scheme_t *futer_color_scheme_new(void) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(schemep->entries, FUTER_NCOLPURPS,
                     sizeof(futer_palette_entry_t *));

    schemep->aentries = FUTER_NCOLPURPS;

    return schemep;
}

futer_color_scheme_t *
futer_color_scheme_copy(futer_color_scheme_t *srcschemep) {
    futer_color_scheme_t *schemep;

    calloc_and_check(schemep, 1, sizeof(futer_color_scheme_t));

    ONE_OF_FUTYPE(schemep, FUTYPE_COLORSCHEME);

    calloc_and_check(schemep->entries, FUTER_NCOLPURPS,
                     sizeof(futer_palette_entry_t *));

    for (int i = 0; i < FUTER_NCOLPURPS; i++)
        schemep->entries[i] = srcschemep->entries[i];

    schemep->aentries = schemep->nentries = FUTER_NCOLPURPS;

    return schemep;
}

xcb_gcontext_t *futer_gimme_pen(futer_color_purpose_enum purpose,
                                void *p) {
    futer_drawable_t *fdp;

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

    if (!futer->color_scheme || !futer->color_scheme->entries[purpose])
        NOPE("default color scheme broken");

    return futer_palette_check_gcs(
               futer->color_scheme->entries[purpose])
        ->gc;
}
