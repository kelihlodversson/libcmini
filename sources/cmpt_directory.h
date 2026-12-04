/* Internal helpers for a serialized directory scan. The caller owns scratch. */
#ifndef CMPT_DIRECTORY_H
#define CMPT_DIRECTORY_H

#include <mint/mintbind.h>
#include <errno.h>

/* A malformed LONG must never narrow to an unrelated fd or BIOS device. */
static inline short __cmpt_directory_fd(long handle)
{
    return (unsigned long)handle <= INT16_MAX ? (short)handle : -EBADF;
}

long __cmpt_read_entry(short fd, unsigned char *scratch,
                       short size, void *name, XATTR *attr, long *status);

#endif
