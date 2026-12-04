#include <mint/cmpt.h>

/* Preserve the cursor API used by existing statically linked clients. */
long mint_dos_first(mint_dos_search *s, _DTA *d, const char *path, short attributes)
{
    return cmpt_fsfirst(s, d, path, attributes);
}

long mint_dos_next(mint_dos_search *s, _DTA *d)
{
    return cmpt_fsnext(s, d);
}

long mint_dos_close(mint_dos_search *s)
{
    return cmpt_search_close(s);
}
