/* Internal helpers for a serialized directory scan. The caller owns scratch. */
#ifndef CMPT_DIRECTORY_H
#define CMPT_DIRECTORY_H

#include <mint/mintbind.h>

long __cmpt_directory_fd(long token);
long __cmpt_read_entry(short fd, long handle, unsigned char *scratch,
                       short size, void *name, XATTR *attr, long *status);

#endif
