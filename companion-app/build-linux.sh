#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${OO_PS4_TOOLCHAIN:?Set OpenOrbis path}"
t=$OO_PS4_TOOLCHAIN
make -C ..
python3 ../tools/sync_bundled_plugin.py ../build/game/ps4_ambient_light.prx
mkdir -p build-linux
for f in source/*.c; do clang --target=x86_64-pc-freebsd12-elf ${AMB_BUILD_FLAGS:-} -O2 -fPIC -funwind-tables -I"$t/include" -I"$t/include/freetype" -I"$t/include/freetype2" -Iinclude -c "$f" -o "build-linux/$(basename "$f" .c).o"; done
ld.lld -m elf_x86_64 -pie --script "$t/link.x" --eh-frame-hdr -o build-linux/app.elf -L"$t/lib" -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2 -lSceNet -lSceSsl -lSceHttp -lSceCommonDialog -lSceImeDialog -lSceMsgDialog -lSceSystemService "$t/lib/crt1.o" build-linux/*.o
"$t/bin/linux/create-fself" -in build-linux/app.elf --out build-linux/app.oelf --eboot eboot.bin --paid 0x3800000000000011
v=$(sed -n 's/^#define APP_VERSION "\(.*\)"/\1/p' include/app_version.h)
p="$t/bin/linux/PkgTool.Core"
"$p" sfo_setentry sce_sys/param.sfo APP_VER --type Utf8 --maxsize 8 --value "$v"
"$p" sfo_setentry sce_sys/param.sfo VERSION --type Utf8 --maxsize 8 --value "$v"
"$t/bin/linux/create-gp4" -out pkg.gp4 --content-id=IV0000-SHMY00091_00-PS4AMBILIGHT0000 --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png $(echo sce_module/* assets/fonts/* assets/ps4_ambient_light.prx)"
"$p" pkg_build pkg.gp4 .
