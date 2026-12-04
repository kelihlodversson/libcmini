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

int main(void)
{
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
