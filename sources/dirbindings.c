/* MiNT directory source bindings. Only a classic m68k archive also targets
 * operating systems predating the native pTOS directory ABI. */
#include <mint/mintbind.h>
#include <mint/cmpt.h>
#include <errno.h>

#if defined(__m68k__) && !defined(PTLIBC_SHARED)
static int classic_directory(void)
{
    return Dreadents(-1, 0, 0, 0) == -ENOSYS;
}
#endif

long Dopendir(const char *path, short mode)
{
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (classic_directory()) return trap_1_wlw(0x128, (long)path, mode);
#endif
    return cmpt_dopendir(path, mode);
}

long Dreaddir(short size, long handle, void *name)
{
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (classic_directory()) return trap_1_wwll(0x129, size, handle, (long)name);
#endif
    return cmpt_dreaddir(size, handle, name);
}

long Dxreaddir(short size, long handle, void *name, struct xattr *attr, long *status)
{
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (classic_directory()) return trap_1_wwllll(0x142, size, handle, (long)name,
                                                 (long)attr, (long)status);
#endif
    return cmpt_dxreaddir(size, handle, name, attr, status);
}

long Drewinddir(long handle)
{
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (classic_directory()) return trap_1_wl(0x12a, handle);
#endif
    return cmpt_drewinddir(handle);
}

long Dclosedir(long handle)
{
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (classic_directory()) return trap_1_wl(0x12b, handle);
#endif
    return cmpt_dclosedir(handle);
}
