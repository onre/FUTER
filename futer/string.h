#pragma once

#include "fubasetypes.h"

typedef struct futer_string_analysis {
    char **whitespace;
    size_t nwhitespace;
    size_t awhitespace;
    char **newlines;
    size_t nnewlines;
    size_t anewlines;
    char **words;
    size_t nwords;
    size_t awords;
} futer_string_analysis_t;

typedef struct futer_string {
    FU_TYPED;
    char *bytes;
    size_t len;

    futer_string_analysis_t *analysis;
} futer_string_t;
