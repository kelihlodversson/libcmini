#ifndef PTLIBC_CLASSIC_DIRECTORY_H
#define PTLIBC_CLASSIC_DIRECTORY_H

#if defined(__m68k__) && !defined(PTLIBC_SHARED)
#include <errno.h>
#include <mint/mintbind.h>

/* Older kernels may ignore FO_DIRECTORY. Probe the enumeration opcode
 * with an invalid descriptor before choosing the classic trap family. */
static __inline__ int classic_directory(void)
{
    return Dreadents(-1, 0, 0, 0) == -ENOSYS;
}
#endif
#endif
