/*
 * main.c
 *
 *  Created on: 29.05.2013
 *      Author: mfro
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <mint/mintbind.h>
#ifdef __ptos__
#include <mint/runtime_context.h>
#endif
#include "lib.h"

extern int main (int, char **, char **);

static long parseargs(BASEPAGE *bp);

extern long _stksize;


#undef isspace
#define isspace(c) ((c) == ' '||(c) == '\t')
#undef isdigit
#define isdigit(c) ((c) >= '0' && (c) <= '9')

#define S(x) #x
#define S_(x) S(x)
#define S__LINE__ S_(__LINE__)



static void _main (int _argc, char **_argv, char **_envp) {
	/* if stderr is not re-directed to a file, force 2 to console
	 * (UNLESS we've been run from a shell we trust, i.e. one that supports
	 *  the official ARGV scheme, in which case we leave stderr be).
	 */
	/* (void) Fforce(2, -1); */

	exit(main(_argc, _argv, _envp));
}

/*
 * A frame-pointer is useless here,
 * because we change the stack inside those functions.
 */
#pragma GCC optimize "-fomit-frame-pointer"
#pragma GCC optimize "-fno-defer-pop"

#if defined(__x86_64__) || defined(__arm__) || defined(__m68k__)
/*
 * The minimal startup on pTOS x86-64: like _crtinit() in main.c, the kernel
 * provides the stack and the memory, so there is no TPA to shrink.  _stksize,
 * if more than 0, is the stack size passed to Psetlimit().  On ARM it is the
 * startup of a process in an address space of its own, which the kernel starts
 * on a private stack (see _crtinit() in main.c).
 */
static void crtinit_private_stack(void) {
	/* its an application */
	_app = 1;

	(void)parseargs(_base);

	if (_stksize > 0L)
		(void)Psetlimit(PSETLIMIT_STACK, _stksize);

	_main(__libc_argc, __libc_argv, environ);
	__builtin_unreachable();
}
#endif

#if defined(__x86_64__)
void _crtinit_noargs(void) {
	crtinit_private_stack();
}
#endif

#if !defined(__x86_64__)
void _crtinit_noargs(void) {
	extern void etext(void);	/* a "function" to fake out pc-rel addressing */

	BASEPAGE *bp;
	long m;
	long freemem;

	/* its an application */
	_app = 1;

	bp = _base;

#if defined(__arm__) || defined(__m68k__)
	/* a private stack, far from the TPA: no TPA to carve a stack out of (main.c) */
	{
		long sp_now;

#if defined(__m68k__)
		__asm__ __volatile__("move.l %%sp,%0" : "=r" (sp_now));
#else
		__asm__ __volatile__("mov %0, sp" : "=r" (sp_now));
#endif
		if (sp_now > (long)bp->p_hitpa || sp_now < (long)bp)
			crtinit_private_stack();
	}
#endif

	/* m = # bytes used by environment + args */
	m = parseargs(bp);

	/* make m the total number of bytes required by program sans stack/heap */
	m += (bp->p_tlen + bp->p_dlen + bp->p_blen + sizeof(BASEPAGE));
	m = (m + 3L) & (~3L);

	/* freemem the amount of free mem accounting for MINFREE at top */
	if ((freemem = (long)bp->p_hitpa - (long)bp - MINFREE - m) <= 0L)
	    goto notenough;

	if (_stksize == -1L) {
		_stksize = freemem >> 1;
	} else if (_stksize == 0L) {	/* free all but MINKEEP */
		_stksize = MINKEEP;
	} else if (_stksize == 1L) { 	/* keep 1/4, free 3/4 */
		_stksize = freemem >> 2;
	} else if (_stksize ==  2L) {	/* keep 1/2, free 1/2 */
		_stksize = freemem >> 1;
	} else if (_stksize == 3L) {	/* keep 3/4, free 1/4 */
		_stksize = freemem - (freemem >> 2); 
	} else {
		if(_stksize < -1L) {	/* keep |_stksize|, use heap for mallocs */
			_stksize = -_stksize;
		}
	}
/*
	if ((s = getenv("STACKSIZE")) != 0)
		_stksize = atoi(s);
*/
	/* make m the total number of bytes including stack */
	_stksize = _stksize & (~3L);
	m += _stksize;

	/* make sure there's enough room for the stack */
	if (((long)bp + m) > ((long)bp->p_hitpa - MINFREE))
	    goto notenough;

	/* keep length of program area */
	_PgmSize = m;

	/*
	 * shrink the TPA,
	 * and set up the new stack to bp + m.
	 * Instead of calling Mshrink() and _setstack, this is done inline here,
	 * because we cannot access the bp parameter after changing the stack anymore.
	 *
	 * See the identical block in main.c's _crtinit() for why the ARM and
	 * m68k versions differ the way they do.
	 */
#if defined(__arm__)
	{
		/* bp + m is only guaranteed 4-byte aligned; see the identical
		 * block in main.c's _crtinit() for why that isn't enough on
		 * ARM and why the round-down below is needed. */
		register long __bp __asm__("r5") = (long)bp;
		register long __m  __asm__("r6") = m;
		__asm__ __volatile__(
			"\tadd   r0, %[bp], %[m]\n" /* r0 = bp + m = new sp */
			"\tbic   r0, r0, #7\n"      /* round down to 8-byte alignment (AAPCS) */
			"\tmov   sp, r0\n"          /* set up the new stack to bp + m */
			"\tmov   r3, %[m]\n"
			"\tmov   r2, %[bp]\n"
			"\tmov   r1, #0\n"
			"\tmov   r0, #0x4a\n" /* Mshrink */
			"\tsvc   #1\n"
			: /* no outputs */
			: [bp] "r" (__bp), [m] "r" (__m)
			: "r0", "r1", "r2", "r3", "r4", "ip", "lr", "cc", "memory"
		);
	}
#else
	__asm__ __volatile__(
		"\tmovel    %0,%%d0\n"
		"\taddl     %1,%%d0\n"
		"\tsubl     #64,%%d0\n" /* push some unused space for buggy OS */
		"\tmovel    %%d0,%%sp\n"/* set up the new stack to bp + m */
		"\tmove.l   %1,-(%%sp)\n"
		"\tmove.l   %0,-(%%sp)\n"
		"\tclr.w    -(%%sp)\n"
		"\tmove.w   #0x4a,-(%%sp)\n" /* Mshrink */
		"\ttrap     #1\n"
		"\tlea      12(%%sp),%%sp\n"
		: /* no outputs */
		: "r"(bp), "r"(m)
		: "d0", "d1", "d2", "a0", "a1", "a2", "cc" AND_MEMORY
	);
#endif


	/* local variables must not be accessed after this point,
	   because we just changed the stack */

	/* establish handlers,  call the main routine */
/*	_init_signal(); */

	/* start profiling, if we were linked with gcrt0.o */

	_main(__libc_argc, __libc_argv, environ);
	/* not reached normally */

notenough:
	Pterm(-1);
}
#endif /* !__x86_64__ */

/*
 * parseargs(bp): parse the environment and arguments pointed to by the
 * basepage. Return the number of bytes of environment and arguments
 * that have been appended to the bss area (the environ and argv arrays
 * are put here, as is a temporary buffer for the command line, if
 * necessary).
 *
 * The MWC extended argument passing scheme is assumed.
 *
 */
static long parseargs(BASEPAGE *bp) {
	long count = 4;		/* compensate for aligning */
	char **envp, **arg;
	char *from;
	/* flag to indicate desktop-style arg. passing */
	long desktoparg;

#ifdef __ptos__
	(void)mint_runtime_current(bp);
#endif

	/* handle the environment first */

	environ = envp = (char **)(( (long)bp->p_bbase + bp->p_blen + 4) & (~3));
	from = bp->p_env;
	while (*from) {

		*envp++ = from;
		count += 4;
		desktoparg = 1;
		while (*from) {
			if (*from == '=') {
				desktoparg = 0;
			}
			from++;
		}
		from++;		/* skip 0 */

/* the desktop (and some shells) use the environment in the wrong
   way, putting in "PATH=\0C:\0" instead of "PATH=C:". so if we
   find an "environment variable" without an '=' in it, we
   see if the last environment variable ended with '=\0', and
   if so we append this one to the last one
 */
		if(desktoparg && envp > &environ[1]) 
		{
		/* launched from desktop -- fix up env */
		    char *p, *q;

		    q = envp[-2];	/* current one is envp[-1] */
		    while (*q) q++;
		    if (q[-1] == '=') {
			p = *--envp;
			while(*p)
			   *q++ = *p++;
		        *q = '\0';
		   }
		}
	}
	*envp++ = (char *)0;
	count += 4;

	__libc_argv = arg = envp;
	*arg++ = "";		/* __libc_argv[0] not available */
	count += 4;

	__libc_argc = 1;		/* at this point __libc_argv[0] is done */
	*arg = (char *) 0;

	return count+4;
}
