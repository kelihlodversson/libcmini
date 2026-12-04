#ifndef _MINT_RUNTIME_CONTEXT_H
#define _MINT_RUNTIME_CONTEXT_H

#include <stddef.h>
#include <stdint.h>
#include <mint/mintbind.h>
#include <mint/cmpt.h>

/* pTOS returns a separate writable record for a shared-VM child. Older
 * kernels and ordinary processes use the image's explicit basepage. */
typedef struct {
    BASEPAGE base;
    cmpt_search_set searches;
} mint_runtime_context;

#define MINT_RUNTIME_PREFIX (offsetof(BASEPAGE, p_dta) + sizeof(char *))
#define S_RUNTIME_CONTEXT (-11)

static __inline__ mint_runtime_context *mint_runtime_current(BASEPAGE *bp)
{
    long value = Ssystem(S_RUNTIME_CONTEXT, bp, MINT_RUNTIME_PREFIX);
    return value > 0 ? (mint_runtime_context *)(uintptr_t)value : 0;
}

/* A new emulated image can replace the inherited runtime within its PROCESS. */
static __inline__ long mint_runtime_bind(BASEPAGE *bp)
{
    return Ssystem(S_RUNTIME_CONTEXT, bp, -(long)MINT_RUNTIME_PREFIX);
}

#if defined(__ptos__)
typedef char mint_runtime_fits_process_record[sizeof(mint_runtime_context) <= 512 ? 1 : -1];
#endif
#endif
