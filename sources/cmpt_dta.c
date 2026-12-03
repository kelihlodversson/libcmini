#include <mint/cmpt.h>

_DTA * __CDECL cmpt_fgetdta(const BASEPAGE *basepage)
{
    return (_DTA *)basepage->p_dta;
}

void __CDECL cmpt_fsetdta(BASEPAGE *basepage, _DTA *dta)
{
    basepage->p_dta = (char *)dta;
}
