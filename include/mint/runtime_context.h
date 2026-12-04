#ifndef _MINT_RUNTIME_CONTEXT_H
#define _MINT_RUNTIME_CONTEXT_H

#include <stddef.h>
#include <stdint.h>
#include <mint/mintbind.h>
#include <mint/cmpt.h>
#include <mint/pinfo.h>

/* pTOS returns a separate writable record for a shared-VM child. Older
 * kernels and ordinary processes use the image's explicit basepage. */
typedef struct {
    BASEPAGE base;
    cmpt_search_set searches;
} mint_runtime_context;

#define MINT_RUNTIME_PREFIX (offsetof(BASEPAGE, p_dta) + sizeof(char *))

static __inline__ mint_runtime_context *mint_runtime_current(BASEPAGE *bp)
{
    struct pinfo_runtime info = { (uint32_t)(uintptr_t)bp, MINT_RUNTIME_PREFIX, 0 };
    if (Pinfo(PINFO_RUNTIME_REGISTER, &info, sizeof(info)) < 0)
        return NULL;
    return (mint_runtime_context *)(uintptr_t)info.override_address;
}

/* A new emulated image can replace the inherited runtime within its PROCESS. */
static __inline__ long mint_runtime_bind(BASEPAGE *bp)
{
    struct pinfo_runtime info = { (uint32_t)(uintptr_t)bp, MINT_RUNTIME_PREFIX, 0 };
    return Pinfo(PINFO_RUNTIME_BIND, &info, sizeof(info));
}

#if defined(__ptos__)
typedef char mint_runtime_fits_process_record[sizeof(mint_runtime_context) <= PINFO_RUNTIME_BYTES ? 1 : -1];
#endif
#endif
