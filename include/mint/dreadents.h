/* Native-endian pTOS directory ABI. All offsets are measured in bytes. */
#ifndef _MINT_DREADENTS_H
#define _MINT_DREADENTS_H
#include <stdint.h>
#include <stddef.h>
#include "fopen.h"

#define GEMDOS_DREADENTS 0x198
/* Raw GEMDOS range error (distinct from the C math errno ERANGE). */
#define PTOS_DIR_ERANGE (-64L)
#define DENT_SHORTNAME 1u
#define DENT_STAT      2u
#define DENT_INO       4u
#define DENT_UTC       8u /* provider supplied 64-bit UTC seconds */
#define DENT_T_UNKNOWN 0
#define DENT_T_FIFO    1
#define DENT_T_CHR     2
#define DENT_T_DIR     4
#define DENT_T_BLK     6
#define DENT_T_REG     8
#define DENT_T_LNK    10
#define DENT_T_SOCK   12

struct ptos_dirent {
    uint32_t reclen;
    uint16_t flags, type;
    uint64_t ino;
    uint16_t namelen, shortlen;
    uint32_t stat_offset;
};

/* Times are local DOS date (high word) and time (low word). */
struct ptos_dirstat {
    uint64_t size, blocks;
    uint32_t blksize, mtime, atime, ctime;
    uint16_t mode, attr, dev, rdev, nlink, uid, gid, reserved;
    int32_t status;
    uint32_t index;
    int64_t mtime_sec, atime_sec, ctime_sec;
};

#define PTOS_DENT_MAX 912u
/* Read one record. The optional upper 15 bits bound the name buffer in
 * provider bytes (including its NUL and, for long names, the 4-byte index).
 * ERANGE leaves the entry pending. */
#define DENT_SINGLE 0x10u
#define DENT_NAME_LIMIT(n) ((uint32_t)(n) << 16)
/* Fcntl on a directory returns its stable open identity and name mode. */
#define PTOS_F_DIRKEY 0x44f0
#define PTOS_DIR_FDMASK 0x7f
#define PTOS_DIR_SHORTKEY 0x80

typedef char ptos_dirent_layout[
    sizeof(struct ptos_dirent) == 24 &&
    offsetof(struct ptos_dirent, reclen) == 0 &&
    offsetof(struct ptos_dirent, flags) == 4 &&
    offsetof(struct ptos_dirent, type) == 6 &&
    offsetof(struct ptos_dirent, ino) == 8 &&
    offsetof(struct ptos_dirent, namelen) == 16 &&
    offsetof(struct ptos_dirent, shortlen) == 18 &&
    offsetof(struct ptos_dirent, stat_offset) == 20 ? 1 : -1];
typedef char ptos_dirstat_layout[sizeof(struct ptos_dirstat) == 80 &&
    offsetof(struct ptos_dirstat, mtime_sec) == 56 &&
    offsetof(struct ptos_dirstat, status) == 48 ? 1 : -1];
#endif
