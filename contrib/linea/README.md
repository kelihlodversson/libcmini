# Line A support

This contribution adds Line A support to pt/libc in case you do not have MiNTLib installed. It is nothing but a recent copy from [MiNTLib](https://github.com/freemint/mintlib).

## Usage

To add these functions and the include file to your pt/libc, simply follow these steps:

1. Enter your pt/libc directory.
2. Copy `linea.c` and `linea.h` to the pt/libc source:<br>
   `$ make -C contrib/linea install`
3. Compile and install pt/libc:<br>
   `$ make all install`<br>
   (or whatever you run to compile and install)
4. Remove `linea.c` and `linea.h` from the pt/libc source:<br>
   `$ make -C contrib/linea uninstall`
