/*
 * getcwd.c
 *
 *  Created on: 25.07.2019
 *      Author: og
 */

#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <mint/osbind.h>
#include <mint/mintbind.h>
#include "lib.h"

#define GEMDOS_ERANGE (-64L)
#define LEGACY_PATH_SIZE 128

static int cwd_range_error(long result)
{
    return result == GEMDOS_ERANGE || result == -ERANGE;
}

static long legacy_getcwd(char *buffer, size_t capacity, short drive)
{
    char path[LEGACY_PATH_SIZE];
    size_t length;
    long result = Dgetpath(path, drive);

    if (result < 0)
        return result;
    length = strlen(path) + 1;
    if (length > capacity)
        return GEMDOS_ERANGE;
    memcpy(buffer, path, length);
    return 0;
}

char* getcwd(char* buffer, size_t bufflen)
{
    const int allocate = buffer == NULL;
    const int grow = allocate && !bufflen;
    const size_t max_size = (size_t)SHRT_MAX + 2;
    size_t capacity = grow ? LEGACY_PATH_SIZE + 2 : bufflen;
    short drive;
    long result;

    if ((long)bufflen < 0 || capacity < 3)
    {
        __set_errno(ERANGE);
        return NULL;
    }

    if (allocate)
    {
        buffer = malloc(capacity);
        if (!buffer)
            return NULL;
    }

    /* Use the same alias for the CWD query and the drive prefix. */
    drive = Dgetdrv();
    for (;;)
    {
        size_t path_size = capacity - 2;
        short size = path_size > SHRT_MAX ? SHRT_MAX : (short)path_size;
        char *larger;

        result = Dgetcwd(buffer + 2, drive + 1, size);
        if (result == -ENOSYS)
        {
            result = legacy_getcwd(buffer + 2, path_size, drive + 1);
            break;
        }
        if (!grow || !cwd_range_error(result) || size == SHRT_MAX)
            break;

        capacity = capacity > max_size / 2 ? max_size : capacity * 2;
        larger = realloc(buffer, capacity);
        if (!larger)
        {
            free(buffer);
            return NULL;
        }
        buffer = larger;
    }

    if (result < 0)
    {
        if (allocate)
            free(buffer);
        __set_errno(cwd_range_error(result) ? ERANGE : ENODEV);
        return NULL;
    }

    buffer[0] = 'A' + drive;
    buffer[1] = ':';
    return buffer;
}
