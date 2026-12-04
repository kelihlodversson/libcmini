# ELF libc uses the matching userspace compatibility DSO. The executable's
# CRT owns the reference to main.
ifneq (,$(CMPT_ARCH_$(CMPT_SDK)))
LIBC_SO_SRCS := $(filter-out $(SRCDIR)/cmpt_%.c $(addprefix $(SRCDIR)/,__main.c main.c minimain.c accmain.c elfentry.c getc.c),$(CSRCS))
LIBC_SO_OBJS := $(patsubst $(SRCDIR)/%.c,%.o,$(LIBC_SO_SRCS))
LIBC_SO_ASM := $(filter-out setstack.S,$(ASRCS))
LIBC_SO_FLAGS := -DPTLIBC_SHARED -fPIC -ffunction-sections -fomit-frame-pointer -fno-stack-protector \
                 -fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables -fno-unwind-tables \
                 -Os -Wall -Wstrict-prototypes -Wmissing-prototypes -Werror \
                 $(filter -DSTDIO_%,$(CFLAGS))
LIBC_SO_DIR := $(BUILDDIR)/shared/$(CMPT_SDK:%-=%)

# SDK libgcc.a uses absolute addresses in its software floating-point code.
# Build just its three arithmetic objects as PIC for the two m68k DSOs.
ifeq ($(CMPT_SDK),m68k-unknown-ptos-prgelf-)
M68K_SOFTFP_DIR := vendor/libgcc/m68k
M68K_SOFTFP_ARCHIVE := libgcc-fp-pic.a
# The SDK's 68020-60 multilib can return floating values in FP0. The
# 68000 multilib supplies soft-float conversions in the matching C ABI.
libc_so_libgcc = $(shell $(CC) -m68000 -msoft-float $(1) -print-libgcc-file-name)
define M68K_SOFTFP_template
$(1)/fp-%.o: $(M68K_SOFTFP_DIR)/lb1sf68.S $(M68K_SOFTFP_DIR)/lb1sf68-fast.S
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) -fPIC -DL_$$* -c $$< -o $$@
$(1)/$(M68K_SOFTFP_ARCHIVE): $(addprefix $(1)/fp-,floatex.o float.o double.o)
	$$(Q)$$(AR) rcs $$@ $$^
endef
$(eval $(call M68K_SOFTFP_template,$(LIBC_SO_DIR),))
$(eval $(call M68K_SOFTFP_template,$(LIBC_SO_DIR)/mfastcall,-mfastcall))
else
libc_so_libgcc = -lgcc
endif

define LIBC_SO_template
$(1)/%.o: $(SRCDIR)/%.c Makefile tools/libc-so.mk tools/libcmpt.mk $(wildcard .config)
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) $$(LIBC_SO_FLAGS) $$(INCLUDE) -MMD -MP -c $$< -o $$@
$(1)/%.o: $(ARCHDIR)/%.S Makefile tools/libc-so.mk tools/libcmpt.mk $(wildcard .config)
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) $$(LIBC_SO_FLAGS) $$(INCLUDE) -MMD -MP -c $$< -o $$@
$(1)/$(3): $(addprefix $(1)/,$(LIBC_SO_OBJS) $(LIBC_SO_ASM:.S=.o)) $(4) $(addprefix $(1)/,$(M68K_SOFTFP_ARCHIVE))
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) -nostdlib -shared \
	  -Wl,-z,text,--no-undefined,--hash-style=sysv,-soname,$(3),-z,now,-z,noexecstack \
	  -Wl,-z,max-page-size=4096,-z,common-page-size=4096,--build-id=none,--exclude-libs,ALL \
	  -o $$@ $$^ $(call libc_so_libgcc,$(2))
.PHONY: $(3)
$(3): $(1)/$(3)
LIBC_DSOS += $(1)/$(3)
-include $(addprefix $(1)/,$(LIBC_SO_OBJS:.o=.d) $(LIBC_SO_ASM:.S=.d))
endef
$(eval $(call LIBC_SO_template,$(LIBC_SO_DIR),,libc.so,$(CMPT_DSO)))
ifeq ($(CMPT_SDK),m68k-unknown-ptos-prgelf-)
$(eval $(call LIBC_SO_template,$(LIBC_SO_DIR)/mfastcall,-mfastcall,libcf.so,$(CMPT_FAST_DSO)))
endif
libs: $(LIBC_DSOS)
install-libs: install-libc-so
.PHONY: install-libc-so
install-libc-so: $(LIBC_DSOS)
	install -d $(PREFIX_FOR_LIB)
	install -m 644 $(LIBC_DSOS) $(PREFIX_FOR_LIB)/
endif
