#include "futer.h"
#include "futypes.h"
#include "fucros.h"

futer_hitbox_t *futer_hitbox_new(
    futer_drawable_t *fdp, futer_size_t *fszp, futer_position_t *fpp,
    int16_t z
) {
    futer_hitbox_t *hitboxp;

    FUCHECK_DRAWABLE(fdp);

    calloc_and_check(hitboxp, 1, sizeof(futer_hitbox_t));

    OF_FUTYPE(hitboxp, FUTYPE_HITBOX);

    hitboxp->owner = fdp;

    if (fszp) {
        FUCHECK(fszp, FUTYPE_SIZE);
        hitboxp->size = fszp;
    } else hitboxp->size = fdp->size;

    if (fpp) {
        FUCHECK(fpp, FUTYPE_POSITION);
        hitboxp->position = fpp;
    } else hitboxp->position = fdp->position;

    hitboxp->z = z;

    return hitboxp;
}
