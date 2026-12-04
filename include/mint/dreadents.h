/* Native-endian pTOS directory ABI. All offsets are measured in bytes. */
#ifndef _MINT_DREADENTS_H
#define _MINT_DREADENTS_H
#include <stdint.h>
#include <stddef.h>

#define GEMDOS_DREADENTS 0x198
#define GEMDOS_DCURSOR   0x199
/* Fopen has a WORD mode. 0x50 is an unused sharing-mode encoding. */
#define PTOS_DIR_OPEN 0x0050
#define PTOS_DIR_CLOEXEC 0x0080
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
/* Compatibility readers put a request in the first eight bytes of a
 * PTOS_DENT_MAX-byte buffer. Dreadents(-1, buf, sizeof(buf), DENT_CURSOR
 * [| DENT_STAT]) replaces it with one record. The process owns the cursor
 * and its independently forked position. name_capacity includes the legacy
 * four-byte prefix in long-name mode. EOF is GEMDOS ENMFIL. */
#define DENT_CURSOR 0x10000UL
struct ptos_cursor_request {
    int32_t handle;
    uint32_t name_capacity;
};
#define DCURSOR_OPEN    0
#define DCURSOR_REWIND  1
#define DCURSOR_CLOSE   2
#define DCURSOR_DELEGATE 3

typedef char ptos_cursor_request_layout[sizeof(struct ptos_cursor_request) == 8 ? 1 : -1];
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
