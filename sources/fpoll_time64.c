#include <mint/mintbind.h>
#include <mint/poll.h>

#define GEMDOS_FPOLL_TIME64 0x194

typedef char pollfd_abi_size[sizeof(POLLFD) == 8 ? 1 : -1];

long Fpoll_time64(POLLFD *fds, uint32_t nfds, int64_t timeout_ms)
{
    uint64_t bits = (uint64_t)timeout_ms;

#if defined(__x86_64__) && defined(__ILP32__)
    /* The native kernel examines full register slots. The x32 function
     * calling convention need not clear the high halves of its arguments. */
    register uint64_t call __asm__("rax") = (UINT64_C(1) << 32) | GEMDOS_FPOLL_TIME64;
    register uint64_t low __asm__("r10") = (uint32_t)bits;
    uint64_t address = (uintptr_t)fds;

    __asm__ volatile ("movl %k1, %k1\n\tsyscall" : "+a"(call), "+D"(address)
                      : "S"((uint64_t)nfds), "d"(bits >> 32), "r"(low)
                      : "r8", "r9", "rcx", "r11", "cc", "memory");
    return (long)call;
#else
    return trap_1_wllll(GEMDOS_FPOLL_TIME64, (long)(uintptr_t)fds, (long)nfds,
                        (long)(uint32_t)(bits >> 32), (long)(uint32_t)bits);
#endif
}
