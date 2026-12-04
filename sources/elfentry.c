/* The executable supplies main with its own C calling convention. */
#ifdef __ELF__
#include "elfcrt.h"

extern int main(int, char **, char **);

void __CDECL __libc_start_elf(const uint32_t *stack, ExitFn finalizer)
{
    __libc_start_main(stack, finalizer, main);
}
#endif
