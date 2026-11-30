/*
 * getcwd.c
 *
 *  Created on: 25.07.2019
 *      Author: og
 */

#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <mint/osbind.h>
#include <mint/mintbind.h>
#include "lib.h"

#define GEMDOS_ERANGE (-64L)


char* getcwd(char* buffer, size_t bufflen)
{
    char path[2 + 128];
    size_t length;
    int drive;
    long result;

    if ((long)bufflen < 0 || (buffer && !bufflen))
    {
        __set_errno(ERANGE);
        return NULL;
    }

    /* Read the same drive we put in the prefix, even if it is changed
     * by another thread before the path call. */
    drive = Dgetdrv();
    result = Dgetcwd(path + 2, drive + 1, sizeof(path) - 2);
    if (result == -ENOSYS)
        result = Dgetpath(path + 2, drive + 1);
    if (result < 0)
    {
        __set_errno((result == GEMDOS_ERANGE || result == -ERANGE) ? ERANGE : ENODEV);
        return NULL;
    }

    path[0] = 'A' + drive;
    path[1] = ':';
    length = strlen(path) + 1;
    if (bufflen && bufflen < length)
    {
        __set_errno(ERANGE);
        return NULL;
    }

    if (!buffer)
    {
        buffer = malloc(bufflen ? bufflen : length);
        if (!buffer)
            return NULL;
    }
    memcpy(buffer, path, length);
    return buffer;
}
