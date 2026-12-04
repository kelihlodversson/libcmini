#if !defined(__m68k__) || defined(__ptos__) || defined(PTLIBC_SHARED)
#include <mint/runtime_context.h>

/* Private forks copy these filters along with their image. The directory
 * handles in either record are independently owned by each PROCESS. */
static cmpt_search_set searches;

void Fsetdta(void *dta)
{
    mint_runtime_context *ctx = mint_runtime_current(_base);
    cmpt_fsetdta(ctx ? &ctx->base : _base, dta);
}

_DTA *Fgetdta(void)
{
    mint_runtime_context *ctx = mint_runtime_current(_base);
    return cmpt_fgetdta(ctx ? &ctx->base : _base);
}

long Fsfirst(const char *path, short attributes)
{
    mint_runtime_context *ctx = mint_runtime_current(_base);
    return cmpt_dta_first(ctx ? &ctx->searches : &searches,
                          cmpt_fgetdta(ctx ? &ctx->base : _base), path, attributes);
}

long Fsnext(void)
{
    mint_runtime_context *ctx = mint_runtime_current(_base);
    return cmpt_dta_next(ctx ? &ctx->searches : &searches,
                         cmpt_fgetdta(ctx ? &ctx->base : _base));
}
#endif
