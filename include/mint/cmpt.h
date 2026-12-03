#ifndef _MINT_CMPT_H
#define _MINT_CMPT_H

#include <mint/dossearch.h>
#include <mint/poll.h>

__BEGIN_DECLS

/* Supply the valid native basepage of the program whose DTA is selected. */
_DTA * __CDECL cmpt_fgetdta(const BASEPAGE *basepage);
void __CDECL cmpt_fsetdta(BASEPAGE *basepage, _DTA *dta);

/* The caller owns a zero-initialized cursor for each DTA. Pass a native
 * result buffer, which may be marshaled back to an emulated guest. */
long __CDECL cmpt_fsfirst(mint_dos_search *search, _DTA *dta,
                          const char *path, short attributes);
long __CDECL cmpt_fsnext(mint_dos_search *search, _DTA *dta);
long __CDECL cmpt_search_close(mint_dos_search *search);

long __CDECL cmpt_fpoll(POLLFD *fds, uint32_t nfds, int32_t timeout_ms);
long __CDECL cmpt_fselect(uint16_t timeout_ms, void *read_mask,
                          void *write_mask, void *except_mask);

__END_DECLS
#endif
