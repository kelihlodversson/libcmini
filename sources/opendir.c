/* opendir routine */

/* under MiNT (v0.9 or better) these use the appropriate system calls.
 * under TOS or older versions of MiNT, they use Fsfirst/Fsnext
 *
 * Written by Eric R. Smith and placed in the public domain
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include <limits.h>
#include <dirent.h>
#include <errno.h>
#define __LIBC_DIR_TRAPS 1
#include <mint/mintbind.h>
#include "lib.h"
#include "classic_directory.h"


#if defined(__m68k__) && !defined(PTLIBC_SHARED)
/* Resolve the fallback pattern once so rewinddir survives a change of cwd. */
static long legacy_open(DIR *d, const char *path)
{
    char cwd[PATH_MAX];
    const char *rest = path;
    size_t len;
    char *p;
    int drive;
    long r;
    _DTA *saved;
    if (*rest && rest[1] == ':') {
        drive = toupper((unsigned char)*rest) - 'A';
        if (drive < 0 || drive >= 26) return -ENODEV;
        rest += 2;
    } else {
        drive = Dgetdrv();
    }
    cwd[0] = 0;
    if (*rest != '/' && *rest != '\\') {
        r = Dgetpath(cwd, drive + 1);
        if (r < 0) return r;
    }
    len = strlen(cwd) + strlen(rest) + 10;
    d->dirname = malloc(len);
    if (!d->dirname) return -ENOMEM;
    p = d->dirname;
    *p++ = 'A' + drive;
    *p++ = ':';
    strcpy(p, cwd);
    p += strlen(p);
    if (*rest != '/' && *rest != '\\') *p++ = '\\';
    while (*rest) {
        *p++ = *rest == '/' ? '\\' : *rest;
        rest++;
    }
    if (p[-1] != '\\') *p++ = '\\';
    strcpy(p, "*.*");
    saved = Fgetdta();
    Fsetdta(&d->dta);
    r = Fsfirst(d->dirname, 0x17);
    Fsetdta(saved);
    d->status = r == 0 ? _STARTSEARCH : _NMFILE;
    return r == -ENOENT ? 0 : r;
}
#endif

DIR *opendir(const char *path)
{
    DIR *d = calloc(1, sizeof(*d));
    long r;
    if (!d) return NULL;
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    /* Older kernels can ignore the Fopen sharing bits. Detect the opcode
     * before opening a file on a kernel that cannot enforce directory type. */
    if (classic_directory()) {
        r = Dopendir(path, 0);
        if ((unsigned long)r < 0xff000000UL) {
            d->handle = r;
            d->status = _DIRHANDLE;
            return d;
        }
        if (r == -ENOSYS) {
            r = legacy_open(d, path);
            if (r == 0) return d;
            free(d->dirname);
        }
    } else
#endif
    {
        r = Fopen(path, FO_DIRECTORY | FO_NOINHERIT);
        if (r >= 0) {
            d->handle = r;
            d->status = _DIRENTS;
            return d;
        }
    }
    free(d);
    __set_errno(-r);
    return NULL;
}
