#if !defined(__m68k__) || defined(__ptos__)
#include <mint/mintbind.h>
#include <mint/cmpt.h>

long Fpoll(void *fds, unsigned long nfds, long timeout_ms)
{
    return cmpt_fpoll(fds, nfds, timeout_ms);
}

int Fselect(unsigned short timeout, void *read_mask, void *write_mask, void *except_mask)
{
    return (int)cmpt_fselect(timeout, read_mask, write_mask, except_mask);
}
#endif
