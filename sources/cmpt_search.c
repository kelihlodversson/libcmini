/* GEMDOS 8.3 searches implemented over MiNT directory handles. */
#include <mint/cmpt.h>
#include "cmpt_directory.h"
#include <errno.h>
#include <string.h>

static void pack_name(const char *s, char out[11])
{
    int field;
    for (field = 0; field < 2; field++) {
        int width = field ? 3 : 8;
        int n = 0;
        while (*s && *s != '.' && *s != '*' && *s != ' ' && n < width) {
            unsigned char c = *s++;
            *out++ = c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
            n++;
        }
        memset(out, *s == '*' ? '?' : ' ', width - n);
        out += width - n;
        if (n == width) while (*s && *s != '.') s++;
        if (*s == '*') s++;
        if (*s == '.') s++;
    }
}

static int matches(const char *name, const char pattern[11])
{
    char packed[11];
    int i;
    pack_name(name, packed);
    for (i = 0; i < 11; i++)
        if (pattern[i] != '?' && pattern[i] != packed[i]) return 0;
    return 1;
}

long cmpt_search_close(mint_dos_search *s)
{
    if (!s->active) return 0;
    s->active = 0;
    return cmpt_dclosedir(s->handle);
}

static long next_match(mint_dos_search *s, _DTA *d, int exact)
{
    XATTR attr;
    char name[sizeof(d->dta_name)];
    unsigned char *scratch;
    long fd, address, r, meta;
    if (!d) return -EFAULT;
    if (!s->active) return -ENMFILES;
    fd = __cmpt_directory_fd(s->handle);
    if (fd < 0) {
        s->active = 0;
        return fd;
    }
    address = Malloc(PTOS_DENT_MAX);
    if (address <= 0) {
        cmpt_search_close(s);
        return address ? address : -ENOMEM;
    }
    scratch = (unsigned char *)address;
    while ((r = __cmpt_read_entry(fd, s->handle, scratch, sizeof(name), name,
                                  &attr, &meta)) == 0) {
        if (!matches(name, s->pattern)) continue;
        if (meta < 0) { r = meta; break; }
        if (attr.st_attr && !(attr.st_attr & (s->attributes | FA_CHANGED | FA_RDONLY)))
            continue;
        if (exact && (r = cmpt_search_close(s)) < 0) break;
        d->dta_attribute = (char)attr.st_attr;
        d->dta_size = attr.st_size;
        d->dta_date = attr.st_mtim.u.d.date;
        d->dta_time = attr.st_mtim.u.d.time;
        strcpy(d->dta_name, name);
        break;
    }
    Mfree(scratch);
    if (r < 0) {
        long closed = cmpt_search_close(s);
        return r == -ENMFILES && closed < 0 ? closed : r;
    }
    return 0;
}

long cmpt_fsnext(mint_dos_search *s, _DTA *d)
{
    return next_match(s, d, 0);
}

static long search_first(mint_dos_search *s, _DTA *d, const char *path, short attributes,
                         long (*open_directory)(const char *, short))
{
    const char *p, *leaf = path;
    char local[128], *dir = local, label[14];
    size_t n;
    long r = cmpt_search_close(s);
    int have_label = 0, wildcard;
    if (r < 0) return r;
    if (!path || !d) return -EFAULT;
    for (p = path; *p; p++)
        if (*p == '/' || *p == '\\' || (p == path + 1 && *p == ':')) leaf = p + 1;
    if (!*leaf) return -ENOENT;
    wildcard = strchr(leaf, '*') != NULL || strchr(leaf, '?') != NULL;
    pack_name(leaf, s->pattern);
    s->attributes = attributes;
    n = leaf - path;
    if (n >= sizeof(local)) {
        long addr = Malloc(n + 1);
        if (addr <= 0) return -ENOMEM;
        dir = (char *)addr;
    }
    memcpy(dir, path, n);
    if (!n) dir[n++] = '.';
    dir[n] = 0;
    if (attributes & FA_LABEL) {
        r = Dreadlabel(dir, label, sizeof(label));
        if (r == 0 && !matches(label, s->pattern)) r = -ENOENT;
        have_label = r == 0;
        if ((attributes & (FA_LABEL | FA_DIR)) == FA_LABEL || (r < 0 && r != -ENOENT)) goto finish;
    }
    r = open_directory(dir, 1);
    if (r < 0) goto finish;
    s->handle = r;
    s->active = 1;
    r = have_label ? 0 : next_match(s, d, !wildcard);
    if (r == -ENMFILES) r = -ENOENT;
finish:
    if (dir != local) Mfree(dir);
    if (r == 0 && have_label) {
        d->dta_attribute = FA_LABEL;
        d->dta_size = d->dta_time = d->dta_date = 0;
        strcpy(d->dta_name, label);
    }
    return r;
}

long cmpt_fsfirst(mint_dos_search *s, _DTA *d, const char *path, short attributes)
{
    return search_first(s, d, path, attributes, cmpt_dopendir);
}

long cmpt_fsfirst_private(mint_dos_search *s, _DTA *d, const char *path, short attributes)
{
    return search_first(s, d, path, attributes, cmpt_dopendir_private);
}
