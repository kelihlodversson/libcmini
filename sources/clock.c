#include <time.h>
#include <mint/osbind.h>
#include <mint/mintbind.h>

/* Native pTOS reads the 200 Hz tick counter through Ssystem. Classic
 * m68k programs can read the documented low-memory address via Supexec. */
#if defined(PTLIBC_SHARED) || defined(__arm__) || defined(__x86_64__)

clock_t clock(void)
{
	return (clock_t)Ssystem(S_GETLVAL, 0x4baL, 0L);
}

#else

#define _hz_200 ((volatile unsigned long *) 0x4baL)

static long get_clock(void)
{
	return *_hz_200;
}

clock_t clock(void)
{
	return Supexec(get_clock);
}

#endif
