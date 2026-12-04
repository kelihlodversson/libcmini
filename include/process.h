#ifndef _PROCESS_H
#define _PROCESS_H

#include <features.h>

__BEGIN_DECLS

#define P_WAIT    0
#define P_NOWAIT  1
#define P_OVERLAY 2

int spawnve(int mode, const char *path, char *const argv[], char *const envp[]);

__END_DECLS
#endif
