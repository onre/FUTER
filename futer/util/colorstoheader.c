#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    size_t len;
    int cnt, n;
    char *line = NULL;
    char *str;
    uint32_t val;

    if (argc != 1) {
        fprintf(stderr, "usage: colorstoheader.c < colors.txt\n");
        return -1;
    }

    cnt = 0;

    while (getline(&line, &len, stdin) != -1)
        if ((line[0] > 0x2f && line[0] < 0x3a)
            || (line[0] > 0x40 && line[0] < 0x47)
            || (line[0] > 0x60 && line[0] < 0x67))
            cnt++;

    printf("#pragma once\n\n");
    printf("static const uint32_t _futer_rgb_values_count    = %d;\n",
           cnt);
    printf("static const uint32_t _futer_rgb_values[%d]      = {", cnt);

    cnt = 0;

    rewind(stdin);

    str = malloc(8);

    while (getline(&line, &len, stdin) != -1)
        if ((line[0] > 0x2f && line[0] < 0x3a)
            || (line[0] > 0x40 && line[0] < 0x47)
            || (line[0] > 0x60 && line[0] < 0x67)) {
            memset(str, 0, 6);
            memcpy(str, line, 6);
            if (!n)
                printf("\n    ");

            val = strtol(str, NULL, 16);

            printf("%8d, ", val);

            if (n == 7)
                n = 0;
            else
                n++;
            cnt++;
        }
    printf("\n};\n\n");

    free(line);
    free(str);

    return 0;
}
