#ifndef PT_LIBC_ELFCRT_H
#define PT_LIBC_ELFCRT_H

#include "lib.h"
#include <stdint.h>
typedef int (*LibcMain)(int, char **, char **);
void __CDECL __libc_start_main(const uint32_t *stack, ExitFn finalizer, LibcMain application)
    __attribute__((noreturn));
void __CDECL __libc_start_elf(const uint32_t *stack, ExitFn finalizer)
    __attribute__((noreturn));

#endif
