/* readdir routine */

/* under MiNT (v0.9 or better) these use the appropriate system calls.
 * under TOS or older versions of MiNT, they use Fsfirst/Fsnext
 *
 * Written by Eric R. Smith and placed in the public domain
 */

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#include <limits.h>
#include <dirent.h>
#include <errno.h>
#define __LIBC_DIR_TRAPS 1
#include <mint/mintbind.h>
#include "lib.h"


struct dirent *readdir(DIR *d)
{
    long r;
    struct dirent *dd;
    if (!d) {
        __set_errno(EBADF);
        return NULL;
    }
    dd = &d->buf;
#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (d->status != _DIRHANDLE) {
        _DTA *olddta;
        /* ordinary TOS search, using Fsnext. Note that the first time through,
         * Fsfirst has already provided valid data for us; for subsequent
         * searches, we need Fsnext.
         */
        if (d->status == _NMFILE)
            return 0;
        if (d->status == _STARTSEARCH)
        {
            d->status = _INSEARCH;
        } else
        {
            olddta = Fgetdta();
            Fsetdta(&(d->dta));
            r = Fsnext();
            Fsetdta(olddta);
            if (r == -ENMFILES)
            {
                d->status = _NMFILE;
                return NULL;
            } else if (r)
            {
                __set_errno(-r);
                return 0;
            }
        }
        dd->d_ino = __inode++;
        strcpy(dd->d_name, d->dta.dta_name);
    } else
#endif
    {
        struct { __uint32_t index; char name[sizeof(dd->d_name)]; } entry;
        r = Dreaddir(sizeof(entry.index) + sizeof(entry.name), d->handle, &entry);
        if (r < 0) {
            if (r != -ENMFILES) __set_errno(-r);
            return NULL;
        }
        dd->d_ino = entry.index;
        strcpy(dd->d_name, entry.name);
    }
    dd->d_off++;
    dd->d_namlen = (short)strlen(dd->d_name);
    return dd;
}
