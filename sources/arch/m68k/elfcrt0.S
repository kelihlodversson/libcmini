#include "libc-symbols.h"
#include "../elf-entry-note.h"

	.text
	.even
	.globl C_SYMBOL_NAME(_start)
	.type C_SYMBOL_NAME(_start), @function
C_SYMBOL_NAME(_start):
	move.l %sp,%a0
	| Use a full-width PC-relative offset on 68000 as well as 68020+.
	| The executable owns main. LD.SO resolves the C entry in the table.
	lea .Lanchor(%pc),%a1
.Lanchor:
	adda.l #(.Lentry-.Lanchor),%a1
	move.l (%a1),-(%sp)
	move.l %d1,-(%sp)
	move.l %a0,-(%sp)
	move.l 4(%a1),%a1
	jsr (%a1)
	illegal
	.size C_SYMBOL_NAME(_start), .-C_SYMBOL_NAME(_start)
	.section .data.rel.ro,"aw",@progbits
	.balign 4
.Lentry:
	.long C_SYMBOL_NAME(main)
	.long C_SYMBOL_NAME(__libc_start_main)
	.section .preinit_array,"aw",@preinit_array
	.balign 4
	.long C_SYMBOL_NAME(__libc_elf_publish_vectors)
	.section .note.GNU-stack,"",@progbits
