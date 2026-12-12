"""Build the release game PRX with native Windows OpenOrbis tools."""
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sdk = Path(os.environ['OO_PS4_TOOLCHAIN']).resolve()
out = root / 'build/game'

def run(*args):
    subprocess.run([str(a) for a in args], cwd=root, check=True)

run(sys.executable, root / 'tools/gen_build_identity.py')
sources = sorted((root / 'plugin/source').glob('*.c')) + [root / p for p in ('common/plugin_common.c', 'common/update_notice.c', 'common/update_version.c', 'crt/crtprx.c', 'third_party/minhook-hde64/hde64.c')]
objects = []
for source in sources:
    obj = out / source.relative_to(root).with_suffix('.o')
    obj.parent.mkdir(parents=True, exist_ok=True)
    run('clang.exe', '--target=x86_64-pc-freebsd12-elf', '-fPIC', '-funwind-tables', '-D__FINAL__=1', '-D__USE_PRINTF__', '-isysroot', sdk, '-isystem', sdk / 'include', '-Iplugin/include', '-Icommon', '-Icompanion-app/include', '-Ithird_party/minhook-hde64', '-c', source, '-o', obj)
    objects.append(obj)
elf = out / 'ps4_ambient_light.elf'
prx = out / 'ps4_ambient_light.prx'
run('ld.lld.exe', '-m', 'elf_x86_64', '-pie', '--export-dynamic-symbol=plugin_load', '--export-dynamic-symbol=plugin_unload', '--script', sdk / 'link.x', '-e', '_init', '--eh-frame-hdr', '-o', elf, *objects, '-L' + str(sdk / 'lib'), '-lSceLibcInternal', '-lkernel', '-lSceSysmodule')
run(sdk / 'bin/windows/create-fself.exe', '-in=' + str(elf), '-out=' + str(out / 'ps4_ambient_light.oelf'), '--lib=' + str(prx), '--paid', '0x3800000000000011')
run(sys.executable, root / 'tools/sync_bundled_plugin.py', prx)
