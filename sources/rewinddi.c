/* rewinddir routine */

/* under MiNT (v0.9 or better) these use the appropriate system calls.
 * under TOS or older versions of MiNT, they use Fsfirst/Fsnext
 *
 * Written by Eric R. Smith and placed in the public domain
 */

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <dirent.h>
#include <errno.h>
#include <sys/types.h>
#define __LIBC_DIR_TRAPS 1
#include <mint/mintbind.h>

#include "lib.h"

void rewinddir(DIR *dirp)
{
    long r;
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    _DTA *olddta;
    if (dirp->status < _DIRHANDLE) {

        /* I wish POSIX had allowed an error to occur here! */
        if (!dirp->dirname)
        {
            return;
        }

        olddta = Fgetdta();
        Fsetdta(&(dirp->dta));
        r = Fsfirst(dirp->dirname, 0x17);
        Fsetdta(olddta);
        if (r == 0)
        {
            dirp->status = _STARTSEARCH;
        } else
        {
            dirp->status = _NMFILE;
        }
    } else if (dirp->status == _DIRHANDLE) {
        r = Drewinddir(dirp->handle);
        if (r < 0) { __set_errno(-r); return; }
    } else
#endif
    {
        r = Fseek(0, dirp->handle, 0);
        if (r < 0) { __set_errno(-r); return; }
    }
    dirp->next = dirp->used = 0;
    dirp->buf.d_off = 0;
}
