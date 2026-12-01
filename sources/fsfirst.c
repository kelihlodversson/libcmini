/* A DTA can be uninitialized, overwritten or switched at any time. Keep
 * handle ownership in the library and never trust the DTA's private bytes. */
#ifndef __m68k__
#include <mint/dossearch.h>
#include <mint/mintbind.h>
#include <errno.h>
#include <stdlib.h>

struct search_slot {
    struct search_slot *next;
    _DTA *dta;
    long pid;
    int busy;
    mint_dos_search search;
};
static struct search_slot *slots;
/* A naturally aligned word supports native atomics on ARMv6 and x32. */
static unsigned int locked;

static struct search_slot **find_slot(_DTA *dta, long pid)
{
    struct search_slot **link = &slots;
    while (*link && ((*link)->dta != dta || (*link)->pid != pid))
        link = &(*link)->next;
    return link;
}

static long search(const char *path, short attributes, int first)
{
    _DTA *dta = Fgetdta();
    long pid = Pgetpid(), result;
    struct search_slot *slot, *candidate = NULL;
    struct search_slot **link;
    if (!dta) return -EFAULT;
    /* Allocate outside the list lock. An existing cursor may still be
     * replaced even if the allocator cannot supply another slot. */
    if (first) candidate = calloc(1, sizeof(*candidate));
    if (__atomic_exchange_n(&locked, 1, __ATOMIC_ACQUIRE)) {
        free(candidate);
        return -EACCES;
    }
    link = find_slot(dta, pid);
    slot = *link;
    if (!slot && candidate) {
        slot = candidate;
        candidate = NULL;
        slot->dta = dta;
        slot->pid = pid;
        *link = slot;
    }
    if (!slot || slot->busy) {
        result = slot ? -EACCES : (first ? -ENOMEM : -ENMFILES);
        __atomic_store_n(&locked, 0, __ATOMIC_RELEASE);
        free(candidate);
        return result;
    }
    slot->busy = 1;
    __atomic_store_n(&locked, 0, __ATOMIC_RELEASE);
    free(candidate);

    result = first ? mint_dos_first(&slot->search, dta, path, attributes) :
                     mint_dos_next(&slot->search, dta);
    while (__atomic_exchange_n(&locked, 1, __ATOMIC_ACQUIRE)) {}
    if (slot->search.active) {
        slot->busy = 0;
        slot = NULL;
    } else {
        *find_slot(dta, pid) = slot->next;
    }
    __atomic_store_n(&locked, 0, __ATOMIC_RELEASE);
    free(slot);
    return result;
}

long Fsfirst(const char *path, short attributes)
{
    return search(path, attributes, 1);
}

long Fsnext(void)
{
    return search(NULL, 0, 0);
}
#endif
