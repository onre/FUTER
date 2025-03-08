#include "futer.h"
#include "fucros.h"
#include "os.h"

void futer_binding_interval_handler(int signum) {
    for (int i = 0; i < futer->bindings->nbindings; i++) {
        futer->bindings->bindings[i]->prev =
            futer->bindings->bindings[i]->now;

        switch (futer->bindings->bindings[i]->width) {
        case 1:
            futer->bindings->bindings[i]->now =
                *futer->bindings->bindings[i]->watch8;
            break;
        case 2:
            futer->bindings->bindings[i]->now =
                *futer->bindings->bindings[i]->watch16;
            break;
        case 4:
            futer->bindings->bindings[i]->now =
                *futer->bindings->bindings[i]->watch32;
            break;
        case 8:
            futer->bindings->bindings[i]->now =
                *futer->bindings->bindings[i]->watch64;
            break;
        default:
            NOPE("corrupted binding!");
        }

        if (futer->bindings->bindings[i]->now
            != futer->bindings->bindings[i]->prev)
            futer->bindings->bindings[i]->callback(
                futer->bindings->bindings[i]->drawable,
                futer->bindings->bindings[i]);

        futer->bindings->bindings[i]->n++;
    }
}

void futer_binding_add(void *p, void *watch, uint8_t width,
                       void (*callback)(void *p, futer_binding_t *bip),
                       void *data) {
    futer_drawable_t *fdp;
    futer_binding_t *binding;

    _p_to_fdp;

    if (!callback)
        NOPE("attempt to register a null callback");

    if (!watch)
        NOPE("attempt to register a null watch address");

    if (width != 1 && width != 2 && width != 4 && width != 8)
        NOPE("binding width nonsensical");

    calloc_and_check(binding, 1, sizeof(futer_binding_t));

    switch (width) {
    case 1:
        binding->watch8 = (uint8_t *) watch;
        binding->now = binding->prev = *binding->watch8;
        break;
    case 2:
        binding->watch16 = (uint16_t *) watch;
        binding->now = binding->prev = *binding->watch16;
        break;
    case 4:
        binding->watch32 = (uint32_t *) watch;
        binding->now = binding->prev = *binding->watch32;
        break;
    case 8:
        binding->watch64 = (uint64_t *) watch;
        binding->now = binding->prev = *binding->watch64;
        break;
    default:
        break;
    }

    binding->drawable = fdp;
    binding->width    = width;
    binding->data     = data;
    binding->callback = callback;

    if (futer->bindings->abindings == futer->bindings->nbindings)
        reallocarray_and_check(futer->bindings->bindings,
                               (futer->bindings->nbindings *= 2),
                               sizeof(futer_binding_t *));

    futer->bindings->bindings[futer->bindings->nbindings] = binding;
    futer->bindings->nbindings++;

#ifdef FUTER_DEBUG_BINDINGS
    debugprintf(D_WTF "registered a binding\n");
#endif
}

void futer_binding_init(void) {
    calloc_and_check(futer->bindings, 1, sizeof(futer_bindings_t));
    calloc_and_check(futer->bindings->bindings, FUTER_INITIAL_BINDINGS,
                     sizeof(futer_binding_t *));
    futer->bindings->abindings = FUTER_INITIAL_BINDINGS;
}
