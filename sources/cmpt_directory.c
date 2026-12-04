/* Translate the snapshot-cursor ABI into the original GEMDOS directory
 * record and XATTR layouts. The kernel owns cursor identity across fork. */
#include <mint/mintbind.h>
#include <mint/cmpt.h>
#include <errno.h>
#include <string.h>

long cmpt_dopendir(const char *path, short mode)
{
    if (mode != 0 && mode != 1) return PTOS_DIR_ERANGE;
    return Dcursor(DCURSOR_OPEN, 0, path, mode);
}

long cmpt_drewinddir(long handle)
{
    return Dcursor(DCURSOR_REWIND, handle, 0, 0);
}

long cmpt_dclosedir(long handle)
{
    return Dcursor(DCURSOR_CLOSE, handle, 0, 0);
}

static int overlaps(const void *p, size_t n, const void *q, size_t m)
{
    uintptr_t a = (uintptr_t)p, b = (uintptr_t)q;
    return a <= b ? b - a < n : a - b < m;
}

static long read_cursor(short size, long handle, void *name, XATTR *attr, long *status)
{
    union { struct ptos_dirent align; unsigned char bytes[PTOS_DENT_MAX]; } buf;
    struct ptos_cursor_request request;
    struct ptos_dirent h;
    uint32_t index;
    unsigned prefix;
    long r;
    if (size <= 0) return PTOS_DIR_ERANGE;
    if (!name) return -EFAULT;
    if (attr && (overlaps(name, size, attr, sizeof(*attr)) ||
                 overlaps(name, size, status, sizeof(*status)) ||
                 overlaps(attr, sizeof(*attr), status, sizeof(*status)))) return -EINVAL;
    request.handle = handle;
    request.name_capacity = size;
    memcpy(buf.bytes, &request, sizeof(request));
    r = Dreadents(-1, buf.bytes, sizeof(buf.bytes), DENT_CURSOR | (attr ? DENT_STAT : 0));
    if (r < 0) return r;
    if (r < (long)sizeof(h) || r > (long)sizeof(buf.bytes)) return -EINVAL;
    memcpy(&h, buf.bytes, sizeof(h));
    prefix = h.flags & DENT_INO ? sizeof(index) : 0;
    if (h.reclen != (uint32_t)r ||
        sizeof(h) + h.namelen >= h.reclen || buf.bytes[sizeof(h) + h.namelen] ||
        prefix + h.namelen + 1U > (unsigned)size) return -EINVAL;
    if (attr) {
        struct ptos_dirstat st;
        long result;
        if (h.stat_offset < sizeof(h) + h.namelen + 1 || h.stat_offset > h.reclen ||
            sizeof(st) > h.reclen - h.stat_offset) return -EINVAL;
        memcpy(&st, buf.bytes + h.stat_offset, sizeof(st));
        result = st.status;
        if (!result) {
            XATTR x;
            memset(&x, 0, sizeof(x));
            x.st_mode = st.mode;
            x.st_ino = st.index;
            x.st_dev = st.dev;
            x.st_rdev = st.rdev;
            x.st_nlink = st.nlink;
            x.st_uid = st.uid;
            x.st_gid = st.gid;
            x.st_size = st.size;
            x.st_blocks = st.blocks;
            x.st_blksize = st.blksize;
            x.st_attr = st.attr;
            x.st_mtim.u.d.time = st.mtime;
            x.st_mtim.u.d.date = st.mtime >> 16;
            x.st_atim.u.d.time = st.atime;
            x.st_atim.u.d.date = st.atime >> 16;
            x.st_ctim.u.d.time = st.ctime;
            x.st_ctim.u.d.date = st.ctime >> 16;
            memcpy(attr, &x, sizeof(x));
        }
        memcpy(status, &result, sizeof(result));
    }
    index = h.ino;
    if (prefix) memcpy(name, &index, prefix);
    memcpy((char *)name + prefix, buf.bytes + sizeof(h), h.namelen + 1);
    return 0;
}

long cmpt_dreaddir(short size, long handle, void *name)
{
    return read_cursor(size, handle, name, 0, 0);
}

long cmpt_dxreaddir(short size, long handle, void *name, XATTR *attr, long *status)
{
    if (!attr || !status) return -EFAULT;
    return read_cursor(size, handle, name, attr, status);
}
