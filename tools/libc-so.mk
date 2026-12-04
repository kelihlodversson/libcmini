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

# Compile the C entry shim into the pTOS ELF startup object so that linking
# elfcrt0.o -lc works with either libc.a or libc.so.
define ELF_CRT_template
$(1)/objs/elfcrt0.o: $(1)/objs/elfentry.o $(1)/objs/elfstart.o
	$$(Q)$$(CC) $$(CFLAGS) -nostdlib -r -o $$@ $$(filter %.o,$$^)
$(1)/objs/elfstart.o: $$(ARCHDIR)/elfcrt0.S
	$$(Q)$$(CC) $$(CFLAGS) $$(INCLUDE) -MMD -MP -c $$< -o $$@
$(1)/objs/elfentry.o: CFLAGS += -fPIC
endef
$(foreach dir,$(LIBDIRS),$(eval $(call ELF_CRT_template,$(dir))))

define LIBC_SO_template
$(1)/%.o: $(SRCDIR)/%.c Makefile tools/libc-so.mk tools/libcmpt.mk $(wildcard .config)
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) $$(LIBC_SO_FLAGS) $$(INCLUDE) -MMD -MP -c $$< -o $$@
$(1)/%.o: $(ARCHDIR)/%.S Makefile tools/libc-so.mk tools/libcmpt.mk $(wildcard .config)
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) $$(LIBC_SO_FLAGS) $$(INCLUDE) -MMD -MP -c $$< -o $$@
$(1)/$(3): $(addprefix $(1)/,$(LIBC_SO_OBJS) $(LIBC_SO_ASM:.S=.o)) $(4)
	$$(Q)$$(CC) $(CMPT_ARCH_$(CMPT_SDK)) $(2) -nostdlib -shared \
	  -Wl,-z,text,--no-undefined,--hash-style=sysv,-soname,$(3),-z,now,-z,noexecstack \
	  -Wl,-z,max-page-size=4096,-z,common-page-size=4096,--build-id=none,--exclude-libs,ALL \
	  -o $$@ $$^ -lgcc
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
