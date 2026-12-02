#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <mint/mintbind.h>

int test_errno;
__ino_t __inode;
static _DTA original, *dta = &original;
static long open_error, opened, closed;
static int positions[16];

_DTA *Fgetdta(void) { return dta; }
void Fsetdta(_DTA *p) { dta = p; }

long Dopendir(const char *p, short mode)
{
    assert(!strcmp(p, ".") && (mode == 0 || mode == 1));
    if (open_error) return open_error;
    assert(opened < 15);
    positions[++opened] = 0;
    return opened;
}
long Dclosedir(long handle)
{
    assert(positions[handle] >= 0);
    positions[handle] = -1;
    closed++;
    return 0;
}
long Drewinddir(long handle) { positions[handle] = 0; return 0; }
long Dreaddir(short size, long handle, void *record)
{
    uint32_t index = 0x81234567;
    assert(size >= 12);
    if (positions[handle]++) return -ENMFILES;
    memcpy(record, &index, 4);
    strcpy((char *)record + 4, "One.txt");
    return 0;
}

#ifdef __m68k__
static int firsts;
int Dgetdrv(void) { return 2; }
long Dgetpath(char *out, short drive)
{
    assert(drive == 3); strcpy(out, "\\HERE"); return 0;
}
long Fsfirst(const char *path, short attr)
{
    assert(!strcmp(path, "C:\\HERE\\.\\*.*") && attr == 0x17 && dta != &original);
    firsts++;
    strcpy(dta->dta_name, "SHORT.TXT");
    return 0;
}
long Fsnext(void) { assert(dta != &original); return -ENMFILES; }
#else
long Pgetpid(void) { return 77; }
long Dreadlabel(const char *p, char *out, short n)
{
    assert(!strcmp(p, ".") && n >= 5); strcpy(out, "DISK"); return 0;
}
long Dxreaddir(short n, long handle, char *out, XATTR *attr, long *xret)
{
    static const char *names[] = {"SUBDIR", "ONE.TXT", "TWO.TXT"};
    int pos = positions[handle]++;
    assert(n >= 8);
    if (pos == 3) return -ENMFILES;
    strcpy(out, names[pos]);
    attr->st_attr = pos ? FA_CHANGED : FA_DIR;
    attr->st_size = 100 + pos;
    attr->st_mtim.u.d.date = 0x5821; attr->st_mtim.u.d.time = 0x1234;
    *xret = 0;
    return 0;
}
#endif

int main(void)
{
    DIR *dir = opendir(".");
    struct dirent *e;
    assert(dir && (e = readdir(dir)) && e->d_ino == 0x81234567 &&
           e->d_off == 1 && !strcmp(e->d_name, "One.txt"));
    errno = 99;
    assert(!readdir(dir) && errno == 99);
    rewinddir(dir);
    assert(readdir(dir)->d_off == 1 && !closedir(dir));
    open_error = -EACCES;
    assert(!opendir(".") && errno == EACCES);
    open_error = -ENOSYS;
#ifdef __m68k__
    dir = opendir(".");
    assert(dir && firsts == 1 && Fgetdta() == &original);
    assert(!strcmp(readdir(dir)->d_name, "SHORT.TXT") && !readdir(dir));
    rewinddir(dir);
    assert(firsts == 2 && readdir(dir)->d_off == 1 && !closedir(dir));
    assert(Fgetdta() == &original);
#else
    _DTA other, saved;
    assert(!opendir(".") && errno == ENOSYS);
    open_error = 0;
    assert(!Fsfirst("*.txt", 0) && !strcmp(dta->dta_name, "ONE.TXT"));
    assert(dta->dta_time == 0x1234 && dta->dta_date == 0x5821 && dta->dta_size == 101);
    Fsetdta(&other);
    assert(Fsnext() == -ENMFILES && !Fsfirst("t?o.txt", 0));
    assert(!strcmp(other.dta_name, "TWO.TXT"));
    assert(!Fsfirst("disk", FA_LABEL | FA_RDONLY) && other.dta_attribute == FA_LABEL);
    assert(Fsnext() == -ENMFILES);
    Fsetdta(&original);
    assert(!Fsnext() && !strcmp(original.dta_name, "TWO.TXT"));
    saved = original;
    assert(Fsnext() == -ENMFILES && !memcmp(&saved, &original, sizeof(saved)));
    assert(Fsfirst("NONE.TXT", 0) == -ENOENT && Fsnext() == -ENMFILES);
#endif
    assert(opened == closed);
    return 0;
}
