#include "utterance.h"

ubject *u_fmt(void) {
    ubject **ups, **upsp;
    ubjstring str;
    ubject *up;
    char *strp, *ubjstrbuf, *origfmtstr, *outbuf, *outbufp;
    size_t alloc;

    if (uarg[0]->type != STRING)
        return &ubadfmt;
    
    ups        = calloc(16, sizeof(ubject *));
    upsp       = ups;

    strp       = strdup(uarg[0]->str(uarg[0]));
    origfmtstr = strp;
    alloc      = 0;

    ubj_deuarg(stakpop(), 0);

    do {
        if (*strp == '#') {
            size_t n;
            *upsp = stakpop();
            if (*upsp == &ustackunder) {
                free(ups);
                return &ustackunder;
            }

            ubjstrbuf = (*upsp)->str(*upsp);
            for (n = 0; n < 1024; n++)
                if (*ubjstrbuf + n)
                    alloc++;
            upsp++;
        } else {
            alloc++;
        }
        strp++;
    } while (*strp != 0);

    outbuf  = calloc(1, alloc);
    outbufp = outbuf;
    upsp    = ups;

    while (*origfmtstr) {
        if (*origfmtstr == '#') {
            ubjstrbuf = (*upsp)->str(*upsp);
            while (*ubjstrbuf)
                *outbufp++ = *ubjstrbuf++;
            origfmtstr++;
            upsp++;
        } else {
            *outbufp++ = *origfmtstr++;
        }
    }

    free(ups);

    str.len = alloc;
    str.bytes = outbuf;
    
    up = ubstantiate(STRING, &str);

    free(outbuf);

    return up;
}

