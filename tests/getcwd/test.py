"""Check the real getcwd binding with modeled GEMDOS calls."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    (work / "mint").mkdir()
    (work / "mint/osbind.h").write_text(
        "short Dgetdrv(void);\nlong Dgetpath(char *, short);\n"
    )
    (work / "mint/mintbind.h").write_text("long Dgetcwd(char *, short, short);\n")
    (work / "errno.h").write_text(
        "extern int errno;\n#define ENOSYS 32\n#define ENODEV 15\n#define ERANGE 88\n"
    )
    test = work / "test.c"
    test.write_text(r'''
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

char *test_getcwd(char *, size_t);
int errno;
static long result, legacy_result;
static const char *path = "\\DATA";
static unsigned sized_calls, legacy_calls;

short Dgetdrv(void) { return 2; }

long Dgetcwd(char *out, short drive, short size)
{
    assert(drive == 3 && size == 128);
    sized_calls++;
    if (!result)
        strcpy(out, path);
    return result;
}

long Dgetpath(char *out, short drive)
{
    assert(drive == 3);
    legacy_calls++;
    if (!legacy_result)
        strcpy(out, path);
    return legacy_result;
}

int main(void)
{
    char output[128];
    char *allocated;

    assert(test_getcwd(output, sizeof(output)) == output);
    assert(!strcmp(output, "C:\\DATA") && sized_calls == 1 && !legacy_calls);

    result = -ENOSYS;
    path = "";
    assert(test_getcwd(output, sizeof(output)) == output);
    assert(!strcmp(output, "C:") && sized_calls == 2 && legacy_calls == 1);
    legacy_result = -46;
    assert(!test_getcwd(output, sizeof(output)) && errno == ENODEV);
    assert(sized_calls == 3 && legacy_calls == 2);

    result = -64;
    assert(!test_getcwd(output, sizeof(output)) && errno == ERANGE);
    result = -46;
    assert(!test_getcwd(NULL, sizeof(output)) && errno == ENODEV);
    assert(sized_calls == 5 && legacy_calls == 2);

    result = 0;
    assert(!test_getcwd(output, 2) && errno == ERANGE);
    allocated = test_getcwd(NULL, 0);
    assert(allocated && !strcmp(allocated, "C:"));
    free(allocated);
    return 0;
}
''')
    program = work / "test"
    subprocess.run(
        [*shlex.split(os.environ.get("HOSTCC", "cc")), "-std=gnu90", "-O2",
         "-Wall", "-Wextra", "-Werror", "-fno-builtin", "-Dgetcwd=test_getcwd",
         "-include", "stdlib.h", "-I", directory, root / "sources/getcwd.c",
         test, "-o", program],
        check=True,
    )
    subprocess.run([program], check=True)

print("getcwd: sized call, EINVFN-only fallback and TOS output format: PASS")
