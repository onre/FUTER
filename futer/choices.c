#include "futer.h"
#include "fucros.h"

futer_choice_t *futer_choice_new(uint64_t value, futer_string *string) {
    futer_choice_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_choice_t));

    OF_FUTYPE(ret, FUTYPE_CHOICE);

    ret->value  = value;
    ret->string = string;

    return ret;
}

void futer_choices_alloc(futer_choices_t *choices, size_t nchoices) {
    calloc_and_check(choices, 1, sizeof(futer_choices_t));
    OF_FUTYPE(choices, FUTYPE_CHOICES);

    if (!nchoices)
        nchoices = FUTER_INITIAL_CHOICES;

    calloc_and_check(choices->choices, nchoices,
                     sizeof(futer_choice_t *));
    choices->achoices = nchoices;
}

void futer_choices_realloc(futer_choices_t *choices) {
    reallocarray_and_check(choices->choices, (choices->achoices *= 2),
                           sizeof(futer_choice_t *));
}

futer_choices_t *futer_choices_new(size_t nchoices) {
    futer_choices_t *ret;

    calloc_and_check(ret, 1, sizeof(futer_choices_t));
    OF_FUTYPE(ret, FUTYPE_CHOICES);
    futer_choices_alloc(ret, nchoices);

    return ret;
}

void futer_choices_add(futer_choices_t *choices,
                       futer_choice_t *choice) {
    FUCHECK(choices, FUTYPE_CHOICES);
    FUCHECK(choice, FUTYPE_CHOICE);

    if (choices->achoices == choices->nchoices)
        futer_choices_realloc(choices);
    choices->choices[choices->nchoices] = choice;
    choices->nchoices++;
}

futer_choices_t *
futer_choices_from_callback(futer_choice_t *(*callback)(void *context),
                            void *context) {
    futer_choices_t *ret;
    futer_choice_t *choicep;

    ret = futer_choices_new(0);

    while ((choicep = callback(context)))
        futer_choices_add(ret, choicep);

    return ret;
}

#if 0
futer_choice_t *futer_choice_new(uint64_t value, futer_string *string) {
    futer_choice_t *ret;
}
#endif
