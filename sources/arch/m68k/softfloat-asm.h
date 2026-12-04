/* Internal helpers shared by the m68k software math routines. */
#include "libc-symbols.h"

	.macro tail_norm_df
#ifdef PTLIBC_SHARED
	.hidden C_SYMBOL_NAME(__norm_df)
	bra.l C_SYMBOL_NAME(__norm_df)
#else
	jmp C_SYMBOL_NAME(__norm_df)
#endif
	.endm

	.macro load_infinity_df
#ifdef PTLIBC_SHARED
	move.l C_SYMBOL_NAME(_infinitydf)@GOTPC(%pc),%a0
	moveml %a0@,%d0-%d1
#elif defined(__mcoldfire__)
	movel C_SYMBOL_NAME(_infinitydf),%d0
	movel C_SYMBOL_NAME(_infinitydf+4),%d1
#else
	moveml C_SYMBOL_NAME(_infinitydf),%d0-%d1
#endif
	.endm
