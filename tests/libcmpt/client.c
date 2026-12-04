/* Run as an ELF client on a volume containing ONE.DAT and TWO.DAT. */
#include <mint/cmpt.h>
#include <mint/mintbind.h>
#include <mint/runtime_context.h>
#include <errno.h>
#include <dirent.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { Cconws("libcmpt failed: " #expr "\r\n"); return 1; } } while (0)

static int directory_abi(void)
{
    static unsigned char storage[4097], reference[PTOS_DENT_MAX];
    unsigned char *buf = storage + 1; /* caller alignment is unrestricted */
    struct ptos_dirent h;
    unsigned flags;
    long fd = Fopen("C:\\", PTOS_DIR_OPEN), dup, other, n, pos, first;
    CHECK(fd >= 0);
    CHECK(Fopen("C:\\ONE.DAT", PTOS_DIR_OPEN) == -ENOTDIR);
    CHECK(Fopen("C:\\", PTOS_DIR_OPEN | 1) == -EACCES);
    CHECK(Dreadents(fd, buf, 0, 0) == PTOS_DIR_ERANGE);
    CHECK(Dreadents(fd, buf, 1, 0) == PTOS_DIR_ERANGE);
    CHECK(Dreadents(fd, buf, 512, 16) == -EINVAL);
    CHECK(Dreadents(fd, (void *)0xfffffff0UL, 32, 0) == -EFAULT);
    CHECK(Dreadents(fd, (void *)0, 512, 0) == -EFAULT);
    for (flags = 0; flags <= (DENT_SHORTNAME | DENT_STAT); flags++) {
        int found = 0;
        CHECK(Fseek(0, fd, 0) == 0);
        memset(buf, 0xab, 4096);
        n = Dreadents(fd, buf, 4096, flags);
        CHECK(n > 0);
        for (pos = 0; pos < n; pos += h.reclen) {
            unsigned end;
            const char *name = (const char *)buf + pos + sizeof(h);
            CHECK(n - pos >= (long)sizeof(h));
            memcpy(&h, buf + pos, sizeof(h));
            CHECK(h.reclen <= (unsigned long)(n - pos) && !(h.reclen & 7));
            end = sizeof(h) + h.namelen + 1;
            CHECK(end <= h.reclen && !name[h.namelen]);
            if (h.shortlen) {
                end += h.shortlen + 1;
                CHECK((flags & DENT_SHORTNAME) && end <= h.reclen && !buf[pos + end - 1]);
            }
            if (!strcmp(name, "ONE.DAT") || !strcmp(name, "one.dat")) {
                found++;
                CHECK(h.type == DENT_T_REG && (h.flags & DENT_INO));
                if (flags & DENT_SHORTNAME)
                    CHECK(h.shortlen == 7 && !strcmp(name + h.namelen + 1, "ONE.DAT"));
            }
            if (flags & DENT_STAT) {
                struct ptos_dirstat st;
                CHECK(h.stat_offset == ((end + 7) & ~7u));
                CHECK(h.stat_offset + sizeof(st) == h.reclen);
                memcpy(&st, buf + pos + h.stat_offset, sizeof(st));
                CHECK(st.status == 0 && (h.flags & DENT_STAT));
            } else CHECK(!h.stat_offset);
            while (end & 7) { CHECK(!buf[pos + end]); end++; }
        }
        CHECK(pos == n && found == 1 && Dreadents(fd, buf, 4096, flags) == 0);
    }
    CHECK(Fseek(0, fd, 0) == 0 && Fseek(1, fd, 0) < 0);
    n = Dreadents(fd, buf, 4096, 0);
    memcpy(&h, buf, sizeof(h));
    first = h.reclen;
    CHECK(n > first && first <= (long)sizeof(reference));
    memcpy(reference, buf, first);
    CHECK(!Fseek(0, fd, 0));
    dup = Fdup(fd);
    other = Fopen("C:\\", PTOS_DIR_OPEN);
    CHECK(dup >= 0 && other >= 0);
    CHECK(Fcntl(fd, 1, F_SETFD) == 0 && Fcntl(fd, 0, F_GETFD) == 1);
    CHECK(Fcntl(dup, 0, F_GETFD) == 0 && !Fcntl(fd, 0, F_SETFD));
    CHECK(Dreadents(dup, buf, first - 1, 0) == PTOS_DIR_ERANGE);
    CHECK(Dreadents(fd, buf, first, 0) == first && !memcmp(buf, reference, first));
    CHECK(Dreadents(dup, buf, 4096, 0) == n - first);
    CHECK(Dreadents(other, buf, first, 0) == first && !memcmp(buf, reference, first));
    CHECK(!Fclose(other) && !Fclose(dup) && !Fclose(fd));
    CHECK(Dreadents(fd, buf, 256, 0) == -EBADF);
    {
        long token = cmpt_dopendir("C:\\", 0), status;
        XATTR attr;
        CHECK(token >= 0 && cmpt_dreaddir(1, token, buf) == PTOS_DIR_ERANGE);
        CHECK(!cmpt_dreaddir(256, token, buf));
        CHECK(!cmpt_drewinddir(token));
        CHECK(!cmpt_dxreaddir(256, token, buf, &attr, &status) && !status);
        CHECK(!cmpt_dclosedir(token) && cmpt_dclosedir(token) == -EBADF);
    }
    return 0;
}

static int batch_directory(void)
{
    static unsigned char buf[2048];
    static const char unicode[] = "Long document \xf0\x9f\x98\x80.txt";
    char msg[100];
    unsigned flags;
    long fd = Fopen("C:\\BATCH", PTOS_DIR_OPEN);
    long unicode_fd = Fcreate("C:\\BATCH\\Long document \xf0\x9f\x98\x80.txt", 0);
    CHECK(fd >= 0 && unicode_fd >= 0 && Fclose(unicode_fd) == 0);
    for (flags = 0; flags <= (DENT_STAT | DENT_SHORTNAME); ++flags) {
        unsigned entries = 0, calls = 0, matched = 0;
        long bytes;
        CHECK(Fseek(0, fd, 0) == 0);
        do {
            long off = 0;
            bytes = Dreadents(fd, buf, sizeof(buf), flags);
            ++calls;
            CHECK(bytes >= 0);
            while (off < bytes) {
                struct ptos_dirent h;
                const char *name = (char *)buf + off + sizeof(h);
                CHECK(bytes - off >= (long)sizeof(h));
                memcpy(&h, buf + off, sizeof(h));
                CHECK(h.reclen <= (unsigned long)(bytes-off) && h.reclen > sizeof(h)+h.namelen);
                if (!strcmp(name, unicode)) {
                    ++matched;
                    if (flags & DENT_SHORTNAME) {
                        CHECK(h.shortlen && h.shortlen <= 12 && h.flags & DENT_SHORTNAME);
                        CHECK(strcmp(name + h.namelen + 1, unicode));
                    }
                }
                if (strcmp(name,".") && strcmp(name,"..")) ++entries;
                off += h.reclen;
            }
        } while (bytes);
        CHECK(matched == 1 && entries == 65 && calls < 10);
        snprintf(msg, sizeof(msg), "Dreadents flags %u: %u files, %u calls including EOF\r\n",
                 flags, entries, calls);
        Cconws(msg);
    }
    CHECK(!Fclose(fd));
    return 0;
}

#if defined(__arm__) || defined(__m68k__)
static int directory_9p(void)
{
    unsigned char buf[2048];
    long fd = Fopen("Q:\\", PTOS_DIR_OPEN), n, off;
    unsigned found = 0;
    uint64_t ids[2] = {0, 0};
    CHECK(fd >= 0);
    while ((n = Dreadents(fd, buf, sizeof(buf), DENT_SHORTNAME | DENT_STAT)) > 0) {
        for (off = 0; off < n;) {
            struct ptos_dirent h;
            struct ptos_dirstat st;
            const char *name = (char *)buf + off + sizeof(h);
            CHECK(n-off >= (long)sizeof(h));
            memcpy(&h, buf + off, sizeof(h));
            CHECK(h.reclen && h.reclen <= (unsigned long)(n-off) &&
                  h.stat_offset && h.stat_offset + sizeof(st) <= h.reclen);
            memcpy(&st, buf + off + h.stat_offset, sizeof(st));
            if (!strcmp(name,"sparse") || !strcmp(name,"hardlink")) {
                unsigned which = *name == 's' ? 0 : 1;
                CHECK((h.flags & (DENT_INO|DENT_STAT|DENT_UTC)) == (DENT_INO|DENT_STAT|DENT_UTC));
                CHECK(h.type == DENT_T_REG && !st.status && st.size == (1ULL<<32)+123);
                CHECK(st.nlink >= 2);
                ids[which] = h.ino;
                found |= 1U << which;
            } else if (!strcmp(name,"link")) {
                CHECK(h.type == DENT_T_LNK);
                found |= 4;
            } else if (!strcmp(name,"mixed.txt") || !strcmp(name,"MIXED.TXT")) {
                CHECK(!(h.flags & DENT_SHORTNAME) && !h.shortlen);
                found |= *name == 'm' ? 8 : 16;
            }
            off += h.reclen;
        }
    }
    CHECK(n == 0 && found == 31 && ids[0] == ids[1] && Fclose(fd) == 0);
    return 0;
}
#endif

/* A private fork inherits the next legacy entry, including a pending entry
 * after ERANGE. Child reads and close must leave the parent at that entry. */
static int forked_directory(void)
{
    char first[16], second[16], actual[16];
    long token = cmpt_dopendir("C:\\BATCH", 1);
    long pid, result;
    CHECK(token > 0);
    CHECK(!cmpt_dreaddir(sizeof(first), token, first));
    CHECK(!cmpt_dreaddir(sizeof(second), token, second));
    CHECK(strcmp(first, second) && !cmpt_drewinddir(token));
    CHECK(!cmpt_dreaddir(sizeof(actual), token, actual) && !strcmp(actual, first));
    CHECK(cmpt_dreaddir(1, token, actual) == PTOS_DIR_ERANGE);
    pid = Pfork();
    CHECK(pid >= 0);
    if (!pid) {
        int ok = !cmpt_dreaddir(sizeof(actual), token, actual) &&
                 !strcmp(actual, second) && !cmpt_dclosedir(token);
        _Exit(ok ? 0 : 1);
    }
    result = Pwaitpid(pid, 0, NULL);
    CHECK(result >= 0 && (result >> 16) == pid && !(result & 0xffff));
    CHECK(!cmpt_dreaddir(sizeof(actual), token, actual) && !strcmp(actual, second));
    CHECK(!cmpt_dclosedir(token));
    Cconws("Legacy directory fork after first entry: PASS\r\n");
    return 0;
}

static int inherited_directory(void)
{
    char keep[12], drop[12], capacity[12];
    char *args[] = { "C:\\EMUCON.TOS", "dir-child", keep, drop, capacity, NULL };
    char *env[] = { NULL };
    unsigned char buf[2048];
    struct ptos_dirent first;
    long fd = Fopen("C:\\", PTOS_DIR_OPEN);
    long marked = Fopen("C:\\", PTOS_DIR_OPEN | PTOS_DIR_CLOEXEC);
    long total;
    CHECK(fd >= 0 && marked >= 0 && Fcntl(marked, 0, F_GETFD) == FD_CLOEXEC);
    total = Dreadents(fd, buf, sizeof(buf), 0);
    CHECK(total > (long)sizeof(first));
    memcpy(&first, buf, sizeof(first));
    CHECK(!Fseek(0, fd, 0));
    snprintf(keep, sizeof(keep), "%ld", fd);
    snprintf(drop, sizeof(drop), "%ld", marked);
    snprintf(capacity, sizeof(capacity), "%lu", (unsigned long)first.reclen);
    CHECK(spawnve(P_WAIT, args[0], args, env) == 0);
    CHECK(Dreadents(fd, buf, sizeof(buf), 0) == total - (long)first.reclen);
    CHECK(!Fclose(fd) && !Fclose(marked));
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 5 && !strcmp(argv[1], "dir-child")) {
        unsigned char record[PTOS_DENT_MAX];
        int capacity = atoi(argv[4]);
        CHECK(capacity > 0 && capacity <= (int)sizeof(record));
        CHECK(Fcntl(atoi(argv[3]), 0, F_GETFD) == -EBADF);
        CHECK(Dreadents(atoi(argv[2]), record, capacity, 0) == capacity);
        return 0;
    }
    BASEPAGE guest = {0};
    cmpt_search_set cursors = {0};
    mint_dos_search first = {0}, second = {0};
    _DTA a, b;
    char name[sizeof(a.dta_name)];
    _DTA *native = cmpt_fgetdta(_base);

    char *args[] = { "ABSENT.TOS", NULL };
    char *env[] = { NULL };
    DIR *dir = opendir("C:\\");
    struct pinfo_runtime info = { 1, 2, 3 };
    CHECK(Pinfo(PINFO_RUNTIME_GET, &info, sizeof(info)) == 0);
    CHECK(!info.image_base && !info.inherit_bytes && !info.override_address);
    CHECK(Pinfo(99, &info, sizeof(info)) == -ENOSYS);
    CHECK(Pinfo(PINFO_RUNTIME_GET, &info, sizeof(info) - 1) == -EINVAL);
    CHECK(Pinfo(PINFO_RUNTIME_GET, NULL, sizeof(info)) == -EFAULT);
    CHECK(Pinfo(PINFO_RUNTIME_REGISTER, &info, sizeof(info)) == -EINVAL);
    info.image_base = (uint32_t)(uintptr_t)_base;
    info.inherit_bytes = MINT_RUNTIME_PREFIX;
    CHECK(Pinfo(PINFO_RUNTIME_REGISTER, &info, sizeof(info)) == 0 && !info.override_address);
    CHECK(Pinfo(PINFO_RUNTIME_BIND, &info, sizeof(info)) == 0 && !info.override_address);
    info.image_base = UINT32_MAX;
    info.override_address = 1;
    CHECK(Pinfo(PINFO_RUNTIME_BIND, &info, sizeof(info)) == -EFAULT && info.override_address == 1);
#if defined(TEST_SHARED_LIBC) && defined(__m68k__)
    /* Even integer formatting must run on a 68030 without a 68882. */
    CHECK(snprintf(name, sizeof(name), "%d", 17) == 2 && !strcmp(name, "17"));
    CHECK(strtod("1.5", NULL) == 1.5);
#endif
    CHECK(!directory_abi() && !batch_directory() && !forked_directory() && !inherited_directory());
#if defined(__arm__) || defined(__m68k__)
    CHECK(!directory_9p());
#endif
    CHECK(dir && readdir(dir));
    rewinddir(dir);
    CHECK(readdir(dir) && !closedir(dir));
    CHECK(spawnve(P_WAIT, args[0], args, env) == -1 && errno == ENOENT);

    CHECK(native == (_DTA *)_base->p_cmdlin);
    cmpt_fsetdta(&guest, &a);
    CHECK(cmpt_fgetdta(&guest) == &a && cmpt_fgetdta(_base) == native);
    CHECK(cmpt_fsfirst(&first, &a, "C:\\*.DAT", 0) == 0);
    strcpy(name, a.dta_name);
    cmpt_fsetdta(&guest, &b);
    CHECK(cmpt_fsfirst(&second, cmpt_fgetdta(&guest), "C:\\*.DAT", 0) == 0);
    CHECK(!strcmp(name, b.dta_name));
    CHECK(cmpt_fsnext(&first, &a) == 0 && strcmp(name, a.dta_name));
    CHECK(cmpt_fsnext(&first, &a) == -ENMFILES);
    CHECK(!cmpt_search_close(&second) && !cmpt_search_close(&second));
    CHECK(!cmpt_dta_first(&cursors, &a, "C:\\*.DAT", 0));
    CHECK(!cmpt_dta_next(&cursors, &a) && cmpt_dta_next(&cursors, &a) == -ENMFILES);
    CHECK(!cmpt_fpoll(NULL, 0, 0));
    CHECK(!cmpt_fselect(1, NULL, NULL, NULL));
    CHECK(!mint_dos_first(&first, &a, "C:\\ONE.DAT", 0));
    CHECK(!strcmp(a.dta_name, "ONE.DAT") && mint_dos_next(&first, &a) == -ENMFILES);
    CHECK(!Fpoll(NULL, 0, 0));
    Cconws("libcmpt dynamic client: PASS\r\n");
    return 0;
}
