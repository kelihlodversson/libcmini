CMPT_SDK := $(notdir $(CROSSPREFIX))
CMPT_ARCH_m68k-unknown-ptos-prgelf- := -m68020 -msoft-float -mlra
CMPT_ARCH_arm-unknown-ptos-elf- := -march=armv6k -marm -mfpu=vfp -mfloat-abi=hard
CMPT_ARCH_x86_64-unknown-ptos-elfx32- := -mx32 -march=x86-64 -Wl,-m,elf32_x86_64

.PHONY: libcmpt.so install-libcmpt
ifneq (,$(CMPT_ARCH_$(CMPT_SDK)))
CMPT_FLAGS := $(CMPT_ARCH_$(CMPT_SDK)) -Os -ffunction-sections -ffreestanding -fPIC -fno-stack-protector \
              -fno-builtin -fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables \
              -fno-unwind-tables -Wall -Wextra -Wstrict-prototypes -Wmissing-prototypes -Werror
CMPT_SRCS := cmpt_dta.c cmpt_directory.c cmpt_search.c cmpt_search_set.c cmpt_poll.c fpoll_time64.c generic/memcpy.c generic/memset.c strchr.c strcpy.c
CMPT_DIR := $(BUILDDIR)/cmpt/$(CMPT_SDK:%-=%)
CMPT_OBJS := $(addprefix $(CMPT_DIR)/,$(CMPT_SRCS:.c=.o))
CMPT_DSO := $(CMPT_DIR)/libcmpt.so

CMPT_DSOS := $(CMPT_DSO)

$(CMPT_OBJS): $(CMPT_DIR)/%.o: $(SRCDIR)/%.c tools/libcmpt.mk
$(CMPT_DSO): $(CMPT_OBJS)

# Distinct 8.3 SONAMEs let stack and register callers share a guest disk.
ifeq ($(CMPT_SDK),m68k-unknown-ptos-prgelf-)
CMPT_FAST_DIR := $(CMPT_DIR)/mfastcall
CMPT_FAST_OBJS := $(addprefix $(CMPT_FAST_DIR)/,$(CMPT_SRCS:.c=.o))
CMPT_FAST_DSO := $(CMPT_FAST_DIR)/libcmptf.so
CMPT_DSOS += $(CMPT_FAST_DSO)
$(CMPT_FAST_OBJS): $(CMPT_FAST_DIR)/%.o: $(SRCDIR)/%.c tools/libcmpt.mk
$(CMPT_FAST_DSO): $(CMPT_FAST_OBJS)
$(CMPT_FAST_OBJS) $(CMPT_FAST_DSO): private CMPT_FLAGS += -mfastcall
.PHONY: libcmptf.so
libcmptf.so: $(CMPT_FAST_DSO)
endif

libcmpt.so: $(CMPT_DSO)
libs: $(CMPT_DSOS)
install-libs: install-libcmpt
install-libcmpt: $(CMPT_DSOS)
	install -d $(PREFIX_FOR_LIB)
	install -m 644 $(CMPT_DSOS) $(PREFIX_FOR_LIB)/

$(CMPT_OBJS) $(CMPT_FAST_OBJS):
	@mkdir -p $(@D)
	$(Q)$(CC) $(CMPT_FLAGS) $(INCLUDE) -MMD -MP -c $< -o $@

$(CMPT_DSOS): $(SRCDIR)/cmpt/exports.map
	$(Q)$(CC) $(CMPT_FLAGS) -nostdlib -shared \
	  -Wl,--gc-sections,-Bsymbolic-functions,-z,text,--no-undefined,--hash-style=sysv,-soname,$(@F),-z,now,-z,noexecstack \
	  -Wl,-z,max-page-size=4096,-z,common-page-size=4096,--build-id=none \
	  -Wl,--version-script,$(SRCDIR)/cmpt/exports.map -o $@ $(filter %.o,$^) -lgcc

-include $(CMPT_OBJS:.o=.d) $(CMPT_FAST_OBJS:.o=.d)
else
libcmpt.so install-libcmpt:
	@echo "libcmpt.so requires CROSSPREFIX for a native pTOS SDK" >&2
	@exit 1
endif
