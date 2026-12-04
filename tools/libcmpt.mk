# The shared library has one native C ABI per SDK, independently of libc.a's
# PRG, short-int and fastcall multilibs.
CMPT_SDK := $(notdir $(CROSSPREFIX))
CMPT_ARCH_m68k-unknown-ptos-prgelf- := -m68020 -mlra
CMPT_ARCH_arm-unknown-ptos-elf- := -march=armv6k -marm -mfpu=vfp -mfloat-abi=hard
CMPT_ARCH_x86_64-unknown-ptos-elfx32- := -mx32 -march=x86-64 -Wl,-m,elf32_x86_64

.PHONY: libcmpt.so install-libcmpt
ifneq (,$(CMPT_ARCH_$(CMPT_SDK)))
CMPT_FLAGS := $(CMPT_ARCH_$(CMPT_SDK)) -Os -ffunction-sections -ffreestanding -fPIC -fno-stack-protector \
              -fno-builtin -fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables \
              -fno-unwind-tables -Wall -Wextra -Wstrict-prototypes -Wmissing-prototypes -Werror
CMPT_SRCS := cmpt_dta.c cmpt_search.c cmpt_search_set.c cmpt_poll.c fpoll_time64.c generic/memcpy.c generic/memset.c strchr.c strcpy.c
CMPT_DIR := $(BUILDDIR)/cmpt/$(CMPT_SDK:%-=%)
CMPT_OBJS := $(addprefix $(CMPT_DIR)/,$(CMPT_SRCS:.c=.o))
CMPT_DSO := $(CMPT_DIR)/libcmpt.so

libcmpt.so: $(CMPT_DSO)
libs: libcmpt.so
install-libs: install-libcmpt
install-libcmpt: libcmpt.so
	install -d $(PREFIX_FOR_LIB)
	install -m 644 $(CMPT_DSO) $(PREFIX_FOR_LIB)/libcmpt.so

$(CMPT_DIR)/%.o: $(SRCDIR)/%.c tools/libcmpt.mk
	@mkdir -p $(@D)
	$(Q)$(CC) $(CMPT_FLAGS) $(INCLUDE) -MMD -MP -c $< -o $@

$(CMPT_DSO): $(CMPT_OBJS) $(SRCDIR)/cmpt/exports.map
	$(Q)$(CC) $(CMPT_FLAGS) -nostdlib -shared \
	  -Wl,--gc-sections,-Bsymbolic-functions,-z,text,--no-undefined,--hash-style=sysv,-soname,libcmpt.so,-z,now,-z,noexecstack \
	  -Wl,-z,max-page-size=4096,-z,common-page-size=4096,--build-id=none \
	  -Wl,--version-script,$(SRCDIR)/cmpt/exports.map -o $@ $(CMPT_OBJS)

-include $(CMPT_OBJS:.o=.d)
else
libcmpt.so install-libcmpt:
	@echo "libcmpt.so requires CROSSPREFIX for a native pTOS SDK" >&2
	@exit 1
endif
