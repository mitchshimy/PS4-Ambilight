"""Synchronize the embedded plugin and its integrity checks with a fresh build."""
import hashlib
import pathlib
import shutil
import sys
root = pathlib.Path(__file__).resolve().parents[1] / 'companion-app'
source = pathlib.Path(sys.argv[1]).resolve()
asset = root / 'assets/ps4_ambient_light.prx'
if source != asset.resolve():
    shutil.copyfile(source, asset)
digest = hashlib.sha256(asset.read_bytes()).hexdigest()
(root / 'include/bundled_plugin_hash.h').write_text('#pragma once\n#define BUNDLED_PLUGIN_SHA256 "' + digest + '"\n')
