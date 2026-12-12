OO_PS4_TOOLCHAIN ?= /opt/OpenOrbis/PS4Toolchain
CC := clang
LD := ld.lld
OUT := build$(if $(filter 1,$(DEBUG)),-debug,)
SHARED := tiling pixel_formats zones gamma color_processing settings config ambient_hook_plan ambient_relocator
SOURCES := $(wildcard source/*.c) $(addprefix ../plugin/source/,$(addsuffix .c,$(SHARED))) ../common/plugin_common.c ../common/update_notice.c ../common/update_version.c ../third_party/minhook-hde64/hde64.c
OBJECTS := $(addprefix $(OUT)/,$(notdir $(SOURCES:.c=.o)))
VPATH := source:../plugin/source:../common:../crt:../third_party/minhook-hde64
CFLAGS := --target=x86_64-pc-freebsd12-elf -MMD -MP -fPIC -funwind-tables -D__FINAL__=$(if $(filter 1,$(DEBUG)),0,1) -D__USE_PRINTF__ -isysroot $(OO_PS4_TOOLCHAIN) -isystem $(OO_PS4_TOOLCHAIN)/include -Iinclude -I../plugin/include -I../common -I../companion-app/include -I../third_party/minhook-hde64 $(if $(filter 1,$(DEBUG)),-g,)
all: $(OUT)/ps4_shell_feed.prx
$(OUT)/%.o: %.c
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@
$(OUT)/ps4_shell_feed.elf: $(OBJECTS)
	$(LD) -m elf_x86_64 -pie --script $(OO_PS4_TOOLCHAIN)/link.x -e _init --eh-frame-hdr -o $@ $(OBJECTS) -L$(OO_PS4_TOOLCHAIN)/lib -lSceLibcInternal -lkernel -lSceSysmodule
$(OUT)/ps4_shell_feed.prx: $(OUT)/ps4_shell_feed.elf
	$(OO_PS4_TOOLCHAIN)/bin/linux/create-fself -in=$< -out=$(OUT)/ps4_shell_feed.oelf --lib=$@ --paid 0x3800000000000011
clean:
	rm -rf $(OUT)

.PHONY: FORCE_IDENTITY
../common/git_ver.h: FORCE_IDENTITY
	python3 ../tools/gen_build_identity.py
$(OBJECTS): ../common/git_ver.h

-include $(OBJECTS:.o=.d)
