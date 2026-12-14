# CI and releases

The active workflow is [CI.yml](../../.github/workflows/CI.yml). It uses OpenOrbis, clang and lld; the GoldHEN SDK is no longer a build dependency.

- `build_prx`: verifies the loader checksum, builds game and Shell Feed release/debug PRXs from source and uploads them.
- `build_pkg`: downloads the fresh game PRX, refreshes its embedded checksum, compiles the companion, generates its SFO from `APP_VERSION`, and packages it on Ubuntu 22.04.
- `publish`: runs on version tags after both jobs succeed; publishes PRXs, loader, companion PKG, three component version files and SHA-256 sidecars. RC tags are marked prerelease. Do not push a production tag before hardware approval.

The companion version is 1.03 and the plugin version is 4.0.3. Local PKG generation and validation succeeded with an OpenSSL 1.1 compatibility runtime.

For local builds see [multi-HEN integration](multi-hen-integration.md). Historical workflow and SDK patch details remain available in Git history.

### v4.0.3 release gate
CI downloads OpenOrbis automatically from the upstream release used by the original workflow. No repository variables are required. The upstream latest archive is not pinned or independently checksum-verified. The runner image and apt packages are not fully locked; bit-for-bit reproducibility is not established. Full Git history is fetched for build identity. The generated header uses the commit timestamp, not wall-clock time. The plugin's legacy numeric ABI remains major/minor; a separate full-version marker detects patch updates; release tags use the full version string. Generate the companion bundled PRX and hash using `python3 tools/sync_bundled_plugin.py build/game/ps4_ambient_light.prx` before a manual Windows package build.

The package runner must have a verified OpenSSL 1.1 runtime available to PkgTool.Core. Local builds may supply it via LD_LIBRARY_PATH; do not substitute OpenSSL 3 with a renamed symlink. The loader source is maintained separately and is not present here.
CI automatically obtains the compatibility runtime from the signed Ubuntu Focal security archive if needed. Remote runner execution has not been validated locally.

The final public versions are 4.0.3 (both PRXs) and 1.03 (companion). CI checks matching PRX versions and companion version format. Final assets will be built by CI on push/tag; runtime app-to-plugin version locking is not required. Each PRX has its own `.prx.sha256` sidecar.

Push build changes or manually dispatch the workflow on main (Markdown-only pushes are ignored). Do not tag `v4.0.3-rc1` until both build jobs pass. The tag run also tests publishing.
