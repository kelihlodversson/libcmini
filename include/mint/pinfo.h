/* pTOS Pinfo wire ABI. All fields are native-endian, including on m68k. */
#ifndef _MINT_PINFO_H
#define _MINT_PINFO_H

#include <stdint.h>

#define GEMDOS_PINFO 0x197
#define PINFO_RUNTIME_GET      0
#define PINFO_RUNTIME_REGISTER 1
#define PINFO_RUNTIME_BIND     2
#define PINFO_RUNTIME_BYTES  512

struct pinfo_runtime {
    uint32_t image_base;       /* REGISTER/BIND: writable userspace record */
    uint32_t inherit_bytes;    /* REGISTER/BIND: prefix inherited by CLONE_VM */
    uint32_t override_address; /* output: zero means use the image default */
};
typedef char pinfo_runtime_size_check[sizeof(struct pinfo_runtime) == 12 ? 1 : -1];

#endif
