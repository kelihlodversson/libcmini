# pt/libc

pt/libc is a small C library for GEMDOS programs on m68k, ARM and x32. It provides C headers, a static library and the startup objects that connect a program's `main` to the operating system. It grew out of [FreeMiNT libcmini](https://github.com/freemint/libcmini) and supports both classic Atari software and [pTOS](https://github.com/kelihlodversson/pTOS).

If you are migrating from libcmini, change the archive name from `libcmini.a` to `libc.a` and the linker option from `-lcmini` to `-lc`. The maintained repository is [kelihlodversson/pt-libc](https://github.com/kelihlodversson/pt-libc). A shared `libc.so` is planned.

## Choose a target

Install GNU Make, Python 3 with `kconfiglib`, and the target GCC and binutils. Put the cross-toolchain's `bin` directory on your `PATH`. The [pTOS SDK](https://github.com/kelihlodversson/pTOS-toolchain) provides the three pTOS cross-toolchains below.

| Target | Make preset | Default compiler prefix | pTOS SDK prefix |
| --- | --- | --- | --- |
| m68k Atari/MiNT, classic a.out toolchain | `mint_defconfig` | `m68k-atari-mint-` | — |
| m68k Atari/MiNT or pTOS, ELF toolchain | `mintelf_defconfig` | `m68k-atari-mintelf-` | `m68k-unknown-ptos-prgelf-` |
| ARM pTOS, hard-float ABI | `ptos_arm_defconfig` | `arm-none-eabi-` | `arm-unknown-ptos-elf-` |
| x32 pTOS, 32-bit pointers and longs in x86-64 mode | `ptos_x86_64_defconfig` | `x86_64-linux-gnux32-` | `x86_64-unknown-ptos-elfx32-` |

Use a separate checkout for each target you build side by side. Make stores the active configuration and generated headers in the source tree. Pass the same `CROSSPREFIX` to each Make invocation when using an SDK prefix.

## Build and link an x32 application

From a clean checkout, select x32 and stage the headers, libraries and startup objects locally.

```sh
cross=x86_64-unknown-ptos-elfx32-
make CROSSPREFIX="$cross" ptos_x86_64_defconfig
make -j4 CROSSPREFIX="$cross" DESTDIR="$PWD/stage" install-include install-libs install-startup
```

Save this program as `hello.c`.

```c
#include <stdio.h>

int main(void)
{
    puts("Hello from pTOS");
    return 0;
}
```

Link the standard pTOS ELF startup object first, the application next, then the staged C library and GCC runtime.

```sh
"${cross}gcc" -mx32 -Os -ffreestanding -fno-pie -nostdlib -static -no-pie \
    -Istage/usr/include -Wl,-e,_start,-q,-z,max-page-size=4096,-z,noseparate-code \
    -Wl,-Ttext-segment=0x400000 \
    stage/usr/lib/elfcrt0.o hello.c -Lstage/usr/lib -lc -lgcc -o hello.elf
```

The result is a static pTOS x32 executable. To build for ARM or m68k, select its preset and compiler prefix from the table. Match the application's ABI to the chosen library variant.

## Configuration and installation

- Use `make menuconfig` after selecting a preset to adjust options such as `STDIO_MAP_NEWLINE` for DOS-style console line endings. The build also accepts flat Make variables such as `ONLY_68K=Y` and `VERBOSE=Y`.
- On m68k, `ONLY_68K=Y` builds the compiler's default variant. The full build can include CPU, ColdFire, soft-float, `-mshort` and `-mfastcall` variants supported by the toolchain. When linking against a staged installation, run the target GCC with the application's flags and `-print-multi-directory` to find the matching library subdirectory. For the m68k ELF toolchain, take the startup object from that subdirectory as well.
- `make install` defaults to `/usr/local/pt-libc/<compiler-target>`. Use `PREFIX=/your/path` for a custom prefix, or `DESTDIR=/your/stage` for a package tree with `usr/include` and `usr/lib`. Use one layout per invocation and pass the same target options used to build the library.
- The build also produces `libiiomini.a` for applications that use integer-only formatted output.

## Runtime conventions

### Program and accessory startup

For standard pTOS ELF entry, `elfcrt0.o` reads `argc`, `argv`, `envp` and the auxiliary vector from the initial stack. It gets the basepage from `AT_PTOS_BASEPAGE`. `AT_EXECFN` preserves the executable pathname even if the caller supplied a different `argv[0]`.

The same ELF binary can run as a program or a desk accessory. The launcher supplies `AT_PTOS_ENTRY_TYPE` (0x5006) with value 0 for a program or 1 for an accessory. A missing tag selects program startup. The CRT sets `_app` before application preinitializers, and both roles retain the initial vectors and loader finalizer. The startup object emits the pTOS entry note used by AES.

For legacy basepage entry, including m68k PRG files, use `crt0.o` or the minimal `minicrt0.o`. On x32 this convention passes the basepage in RDI and the program/accessory role in RSI. Both startup objects keep the pTOS-provided stack and apply a positive `_stksize` through `Psetlimit`.

### Launch and exit

`Pexecve(mode, path, argv, envp)` takes explicit, NULL-terminated argument and environment vectors. Mode 0 waits and returns the child's exit status, mode 100 returns its PID, and mode 200 replaces the caller. The POSIX `execve` wrapper uses mode 200 and reports failure with `-1` and `errno`.

On m68k, an `EINVFN` response selects historical `Pexec` with the same mode and extended `ARGV=` encoding. An empty argument uses the NULL-index extension. Inputs the legacy block cannot represent, including an empty argument vector, fail with `ERANGE`. On ARM and x32, the source-compatible `Pexec` wrapper translates pathname modes 0, 100 and 200 to vector calls. A NULL environment inherits `environ`. Staged basepage modes return `EINVFN`.

`exit` runs `atexit` callbacks in reverse registration order, runs the ELF loader finalizer if supplied, and calls `Ptermgrp` for process-wide termination. `EINVFN` or `EINVAL` selects legacy `Pterm`. An unexpected return enters a `Syield` loop. Callers that need thread-only exit in a managed process can use raw `Pterm`. Peers created with `CLONE_VM` share the callback list.

### Directory searches

`opendir`, `readdir`, `rewinddir` and `closedir` use MiNT directory handles. In normal mode, `readdir` returns the directory index and long filename. On m68k, `opendir` falls back to classic `Fsfirst`/`Fsnext` when `Dopendir` returns `EINVFN`. Other open errors propagate through `errno`.

On ARM and x32, legacy source can use `Fsfirst`/`Fsnext` through `<mint/osbind.h>`. Searches use the current DTA, return short aliases and DOS metadata, and release the handle on replacement or exhaustion. Emulators can explicitly own and close a search cursor through `<mint/dossearch.h>`.

## Testing and contributing

Run the hosted syscall and compatibility tests from the repository root.

```sh
for suite in dirent exit fpoll_time64 getcookie getcwd pexecve; do
    python3 "tests/$suite/test.py" || exit 1
done
```

With the relevant cross-compilers installed, `sh tests/exit/test-abi.sh` also checks the target ABI builds. Please use four spaces for indentation in new C code and remove trailing whitespace. See the [license](LICENSE.txt).
