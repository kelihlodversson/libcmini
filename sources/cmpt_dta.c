#include <mint/cmpt.h>

_DTA *cmpt_fgetdta(const BASEPAGE *basepage)
{
    return (_DTA *)basepage->p_dta;
}

void cmpt_fsetdta(BASEPAGE *basepage, _DTA *dta)
{
    basepage->p_dta = (char *)dta;
}
