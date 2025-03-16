#include "futer.h"
#include "fucros.h"
#include "event.h"
#include "font.h"

futer_style_t *futer_style_new(futer_style_t *srcstyle) {
    futer_style_t *fsp;

    if (srcstyle) FUCHECK(srcstyle, FUTYPE_STYLE);
    else srcstyle = futer_get_default_style();

    calloc_and_check(fsp, 1, sizeof(futer_style_t));

    ONE_OF_FUTYPE(fsp, FUTYPE_STYLE);

    futer_style_copy_values(fsp, srcstyle);

    return fsp;
}

void futer_style_calculate_em16ths(
    futer_style_t *fsp, futer_scale_factor_t scale
) {
    FUCHECK(fsp, FUTYPE_STYLE);

    for (int i = 0; i < 256; i++) {
        int a, b;

        a = fsp->font->em * (i & 0xf) / EMNOMINATOR;
        b = fsp->font->em * (i >> 4);

        fsp->em16ths[i] =
            (futer_scale_factor_t) (a + b) * scale / FUTER_BASE_SCALE;
    }

#ifdef FUTER_DEBUG_EMS
    for (int i = 0; i <= 16; i++)
        debugprintf(
            D_LOL "scale 0x%02x:  %-2d/16th = %d px\n",
            scale,
            i,
            fsp->em16ths[i]
        );
#endif
}

void futer_style_copy_values(futer_style_t *dst, futer_style_t *src) {
    FUCHECK(dst, FUTYPE_STYLE);
    FUCHECK(src, FUTYPE_STYLE);

    dst->button_border_width = src->button_border_width;
    dst->border_width        = src->border_width;
    dst->font                = src->font;
    dst->margin              = src->margin;
    dst->color_scheme = futer_color_scheme_copy(src->color_scheme);

    memcpy(dst->em16ths, src->em16ths, sizeof dst->em16ths);
}
