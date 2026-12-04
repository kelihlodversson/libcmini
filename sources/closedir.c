/* closedir routine */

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


int closedir(DIR *dirp)
{
    long r = 0;

    /* The GNU libc closedir returns gracefully if a NULL pointer is
       passed.  We follow here.  */
    if (dirp == NULL)
    {
        __set_errno(EBADF);
        return -1;
    }

#if defined(__m68k__) && !defined(PTLIBC_SHARED)
    if (dirp->status < _DIRHANDLE) free(dirp->dirname);
    else if (dirp->status == _DIRHANDLE) r = Dclosedir(dirp->handle);
    else
#endif
        r = Fclose(dirp->handle);
    free(dirp);
    if (r < 0) { __set_errno(-r); return -1; }
    return 0;
}
