#pragma once

typedef struct ubject {
    struct ubjectt *type;
    struct ubjectm **meths;
    void *avoid; /* instance storage */
} ubject;

typedef struct uknown {
    ubject *ubj;
    char *name;
    int refcnt;
} uknown;

typedef struct ubjectm {
    char *name;
    char *desc;
    ubject *ubj;

} ubjectm;

typedef struct ubjectt {
    char *name;
    char *desc;
    char *fmt;
    ubjectm **meths;
    ubject *urbject;
} ubjectt;

extern ubject **urbjects; /* ur-bject is the prototype whose copies
			   * are new instances of the ubject.
			   */

void ubjinit(void);

/* register an ubject type, add it to urbjects and return a pointer to
 * the ur-bject.
 */
ubject *ubjtreg(ubjectt *);
