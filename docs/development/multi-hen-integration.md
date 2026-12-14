# Multi-HEN integration

The independent implementation is now the only active game and Shell Feed source, in `plugin/` and `shell-feed/`. Shared helpers, startup and decoder live in `common/`, `crt/` and `third_party/`. Legacy code remains in Git history only. No GoldHEN SDK is needed.

NexHEN can activate BinLoader from the app; GoldHEN requires manual activation with a native notification. ps4HEN has no supported BinLoader path. Missing dependencies remain visible to users. The companion remains v1.03.

Run `make`, `make -C shell-feed` and `python3 tools/sync_bundled_plugin.py build/game/ps4_ambient_light.prx` before building the app with `bash companion-app/build-linux.sh`. CI downloads the fresh game build and regenerates the embedded checksum. Debug builds enable diagnostic flags and symbols; release builds omit debug-only flags. Host tests are local-only.

Prior hardware results are not new validation of this build. See [v1.09 validation](V1.09_CONSOLE_VALIDATION.md) and [Shell Feed validation](v1.11-shell-feed-validation.md). Fresh-installation and final cleanup regression results are recorded in the [release guide](../release-notes/multi-hen-v4.0.3.md#validation). PS4 Pro coverage remains outstanding. Older technical notes may describe historical implementations.
