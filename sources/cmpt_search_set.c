#include <mint/cmpt.h>
#include <errno.h>

/* order[0..used) is a permutation of the initialized slots, newest first.
 * Only metadata is locked. Directory operations can block. */
static long run(cmpt_search_set *set, _DTA *dta, const char *path, short attr,
                long (*first)(mint_dos_search *, _DTA *, const char *, short))
{
    unsigned int pos, index;
    long result;
    if (!dta) return -EFAULT;
    if (__atomic_test_and_set(&set->lock, __ATOMIC_ACQUIRE)) return -EACCES;
    for (pos = 0; pos < set->used; pos++)
        if (set->slots[set->order[pos]].dta == dta) break;
    if (pos == set->used) {
        if (!first) {
            __atomic_clear(&set->lock, __ATOMIC_RELEASE);
            return -ENMFILES;
        }
        if (pos < sizeof(set->order)) {
            set->order[pos] = pos;
            set->used++;
        } else {
            /* Prefer an exhausted search, otherwise evict the oldest idle one. */
            unsigned int candidate = pos;
            while (pos) {
                index = set->order[--pos];
                if (set->slots[index].busy) continue;
                if (candidate == set->used) candidate = pos;
                if (!set->slots[index].dta) {
                    candidate = pos;
                    break;
                }
            }
            pos = candidate;
            if (pos == set->used) {
                __atomic_clear(&set->lock, __ATOMIC_RELEASE);
                return -EACCES;
            }
        }
    }
    index = set->order[pos];
    if (set->slots[index].busy) {
        __atomic_clear(&set->lock, __ATOMIC_RELEASE);
        return -EACCES;
    }
    set->slots[index].busy = 1;
    set->slots[index].dta = dta;
    while (pos) {
        set->order[pos] = set->order[pos - 1];
        pos--;
    }
    set->order[0] = index;
    __atomic_clear(&set->lock, __ATOMIC_RELEASE);
    result = first ? first(&set->slots[index].cursor, dta, path, attr) :
                     cmpt_fsnext(&set->slots[index].cursor, dta);
    while (__atomic_test_and_set(&set->lock, __ATOMIC_ACQUIRE)) {}
    if (!set->slots[index].cursor.active) set->slots[index].dta = 0;
    set->slots[index].busy = 0;
    __atomic_clear(&set->lock, __ATOMIC_RELEASE);
    return result;
}

long cmpt_dta_first(cmpt_search_set *set, _DTA *dta, const char *path, short attr)
{
    return run(set, dta, path, attr, cmpt_fsfirst);
}

long cmpt_dta_first_private(cmpt_search_set *set, _DTA *dta, const char *path, short attr)
{
    return run(set, dta, path, attr, cmpt_fsfirst_private);
}

long cmpt_dta_next(cmpt_search_set *set, _DTA *dta)
{
    return run(set, dta, 0, 0, 0);
}
