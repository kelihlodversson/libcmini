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
    if (d->status < _DIRHANDLE) {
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
    } else if (d->status == _DIRHANDLE) {
        struct { __uint32_t index; char name[sizeof(dd->d_name)]; } entry;
        r = Dreaddir(sizeof(entry.index) + sizeof(entry.name), d->handle, &entry);
        if (r < 0) {
            if (r != -ENMFILES) __set_errno(-r);
            return NULL;
        }
        dd->d_ino = entry.index;
        strcpy(dd->d_name, entry.name);
    } else
#endif
    {
        struct ptos_dirent h;
        unsigned available;
        const unsigned char *record;
        if (d->next == d->used) {
            r = Dreadents(d->handle, d->records, sizeof(d->records), 0);
            if (r <= 0) {
                if (r < 0) __set_errno(-r);
                return NULL;
            }
            if ((unsigned long)r > sizeof(d->records)) goto malformed;
            d->next = 0;
            d->used = r;
        }
        record = d->records + d->next;
        available = d->used - d->next;
        if (available < sizeof(h)) goto malformed;
        memcpy(&h, record, sizeof(h));
        if (h.reclen > available || (h.reclen & 7) ||
            sizeof(h) + h.namelen >= h.reclen || h.namelen >= sizeof(dd->d_name) ||
            record[sizeof(h) + h.namelen]) goto malformed;
        memcpy(dd->d_name, record + sizeof(h), h.namelen + 1);
        dd->d_ino = h.flags & DENT_INO ? h.ino : 0;
        d->next += h.reclen;
    }
    dd->d_off++;
    dd->d_namlen = (short)strlen(dd->d_name);
    return dd;
malformed:
    __set_errno(EINVAL);
    return NULL;
}
