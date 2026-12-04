#ifndef _MINT_FOPEN_H
#define _MINT_FOPEN_H

/* Directory-only GEMDOS open. The 16-bit mode reserves sharing value 0x50. */
#define FO_DIRECTORY 0x0050
#define FO_NOINHERIT 0x0080
/* Select the provider's 8.3 namespace with FO_DIRECTORY. */
#define FO_SHORTNAME 0x1000
/* With FO_DIRECTORY, omit this binding when cloning a process. */
#define FO_CLOFORK   0x2000

#endif
