OO_PS4_TOOLCHAIN ?= /opt/OpenOrbis/PS4Toolchain
CC := clang
LD := ld.lld
OUT := build/game$(if $(filter 1,$(DEBUG)),-debug,)
SOURCES := $(wildcard plugin/source/*.c) common/plugin_common.c common/update_notice.c common/update_version.c crt/crtprx.c third_party/minhook-hde64/hde64.c
OBJECTS := $(addprefix $(OUT)/,$(SOURCES:.c=.o))
CFLAGS := --target=x86_64-pc-freebsd12-elf -MMD -MP -fPIC -funwind-tables -D__FINAL__=$(if $(filter 1,$(DEBUG)),0,1) -D__USE_PRINTF__ -isysroot $(OO_PS4_TOOLCHAIN) -isystem $(OO_PS4_TOOLCHAIN)/include -Iplugin/include -Icommon -Icompanion-app/include -Ithird_party/minhook-hde64 $(if $(filter 1,$(DEBUG)),-g,)
.PHONY: all clean
all: $(OUT)/ps4_ambient_light.prx
$(OUT)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/ps4_ambient_light.elf: $(OBJECTS)
	$(LD) -m elf_x86_64 -pie --export-dynamic-symbol=plugin_load --export-dynamic-symbol=plugin_unload --script $(OO_PS4_TOOLCHAIN)/link.x -e _init --eh-frame-hdr -o $@ $(OBJECTS) -L$(OO_PS4_TOOLCHAIN)/lib -lSceLibcInternal -lkernel -lSceSysmodule
$(OUT)/ps4_ambient_light.prx: $(OUT)/ps4_ambient_light.elf
	$(OO_PS4_TOOLCHAIN)/bin/linux/create-fself -in=$< -out=$(OUT)/ps4_ambient_light.oelf --lib=$@ --paid 0x3800000000000011
clean:
	rm -rf $(OUT)

.PHONY: FORCE_IDENTITY
common/git_ver.h: FORCE_IDENTITY
	python3 tools/gen_build_identity.py
$(OBJECTS): common/git_ver.h

-include $(OBJECTS:.o=.d)
