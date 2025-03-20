#include "../futer.h"
#include "../futypes.h"
#include "../string.h"

#define WINDEX 14
#define CINDEX 33

int main(int argc, char **argv) {
    futer_string_index_t res;
    futer_string_t *stringp;
    int wcnt = 0;

    stringp  = futer_string_new(FUTER_IPSUM);

    for (int i = 0; i < stringp->len - 1; i++) {
        if (FUTER_IS_WHITESPACE(stringp->bytes[i])) {
            wcnt++;
            if (wcnt == WINDEX) printf(" " D_TURQUOISE_BLACK);
            else if (wcnt == WINDEX + 1) printf(D_NC " ");
            else putc(' ', stdout);
        } else if (i == CINDEX) {
            printf(D_PURPLE_BLACK "%c" D_NC, stringp->bytes[i]);
            fflush(stdout);
        } else putc(stringp->bytes[i], stdout);
    }

    printf(
        "\n                  word(%d): ", WINDEX

    );

    res = futer_string_word(stringp, WINDEX);
    for (int i = res; i < stringp->len; i++)
        if (i == res) {
            printf(D_BG_PURPLE "%c", stringp->bytes[i]);
            fflush(stdout);
        } else if (FUTER_IS_WHITESPACE(stringp->bytes[i])) break;
        else putc(stringp->bytes[i], stdout);

    printf(D_NC);

#if 0
    for (int i = 0; i < CINDEX + 10; i++)
        if (i == CINDEX) {
            printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
            fflush(stdout);
        } else putc(stringp->bytes[i], stdout);
#endif

    printf("\n             prev_word(%d): ", CINDEX);

    res = futer_string_prev_word(stringp, CINDEX, NULL);
    if (res != -1) {
        for (int i = res - 10; i < stringp->len && i < res + 10; i++)
            if (i == res) {
                printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
                fflush(stdout);
            } else putc(stringp->bytes[i], stdout);
    } else printf("not found!");

    printf("\n    prev_word_boundary(%d): ", CINDEX);
    res = futer_string_prev_word_boundary(stringp, CINDEX, NULL);
    if (res != -1) {
        for (int i = res - 10; i < stringp->len && i < res + 10; i++)
            if (i == res) {
                printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
                fflush(stdout);
            } else putc(stringp->bytes[i], stdout);
    } else printf("not found!");

    printf("\n             next_word(%d): ", CINDEX);

    res = futer_string_next_word(stringp, CINDEX, NULL);
    if (res != -1) {
        for (int i = res - 10; i < stringp->len && i < res + 10; i++)
            if (i == res) {
                printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
                fflush(stdout);
            } else putc(stringp->bytes[i], stdout);
    } else printf("not found!");


    printf("\n    next_word_boundary(%d): ", CINDEX);
    res = futer_string_next_word_boundary(stringp, CINDEX, NULL);
    if (res != -1) {
        for (int i = res - 10; i < stringp->len && i < res + 10; i++)
            if (i == res) {
                printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
                fflush(stdout);
            } else putc(stringp->bytes[i], stdout);
    } else printf("not found!");

    printf("\ncurrent_word_beginning(%d): ", CINDEX);
    res = futer_string_current_word_beginning(stringp, CINDEX, NULL);
    if (res != -1) {
        for (int i = res - 10; i < stringp->len && i < res + 10; i++)
            if (i == res) {
                printf(D_BG_PURPLE "%c" D_NC, stringp->bytes[i]);
                fflush(stdout);
            } else putc(stringp->bytes[i], stdout);
    } else printf("not found!");


    printf("\n");

    return 0;
}
