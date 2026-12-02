#ifndef _MINT_DOSSEARCH_H
#define _MINT_DOSSEARCH_H

#ifndef __m68k__
#include <mint/ostruct.h>

__BEGIN_DECLS
/* Caller-owned cursor for emulators with a guest DTA. Zero-initialize before
 * first use. Replacing/exhausting a search or explicitly closing it releases
 * its native directory handle. The DTA receives only completed results. */
typedef struct {
    long handle;
    short active, attributes;
    char pattern[11];
} mint_dos_search;

long mint_dos_first(mint_dos_search *, _DTA *, const char *, short);
long mint_dos_next(mint_dos_search *, _DTA *);
long mint_dos_close(mint_dos_search *);
__END_DECLS
#endif /* !__m68k__ */
#endif
