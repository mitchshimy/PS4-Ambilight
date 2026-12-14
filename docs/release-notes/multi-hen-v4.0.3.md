# Unified release: v4.0.3 / companion v1.03

This guide covers the changes since the previous public plugin v4.0.2 and companion v1.03. For a quick summary see the [changelog](../../CHANGELOG.md#v403--multi-hen-release-companion-v103).

## Setup and compatibility

Use one companion PKG and one game PRX across GoldHEN, nexHEN and ps4HEN. The companion detects the active HEN, offers manual selection when detection is inconclusive, and installs/registers the plugin for that HEN. Missing dependencies are shown rather than silently repaired. Follow the [quick start](../../README.md#quick-start).

Shell Feed is optional on all three HENs. On ps4HEN, complete Home installation and send the BIN externally; only the Shell Feed PRX is managed and automatic startup is unavailable. GoldHEN requires manual BinLoader activation; nexHEN supports enabling it from the companion and configuring its native startup registry. When enabling Shell Feed from Set up requires intervention, Home presents the necessary action and returns to Set up after success. Actions initiated on Home stay there. See [Shell Feed setup](../../README.md#shell-feed-optional) and [firmware coverage](../../shell-feed/docs/support-matrix.md).

Netflix capture was restored through a narrow executable mapping validation change rather than a title-specific bypass. See [investigation](../debugging/netflix-hook-memory-validation.md). Existing PS4 Pro limitations still apply.

## Updates and maintenance

At startup the companion checks its version and all installed game and Shell Feed assets, including disabled components. A single native Yes/No prompt lists available updates. Download, checksum verification, installation and package cleanup stages appear in the Home status line. Missing components remain manual installation or repair actions. Verified packages are saved in `/data/pkgs` on nexHEN or `/data/pkg` otherwise for manual installation. Older Ambilight packages are removed only after the verified replacement is published; unrelated packages are untouched. A known app update defers maintenance. See [storage layout](../development/storage-layout.md).

Game and Shell Feed independently check release versions and show native notices. They do not install updates. The game worker also checks the companion version. Successful checks have a 24-hour cooldown; attempts have a one-hour retry interval. See [update notices](../development/plugin-update-notices.md).

The local update server override remains available in production builds. To test against your PC, add to the shared INI:

```ini
[dev]
update_base_url=http://YOUR_PC_IP:8000
```

Use [local install testing](../development/local-install-testing.md) for server commands. Remove the override to return to production updates. After a fresh install, the override must be configured again for local testing.

## Diagnostics and builds

Compatibility reports and Shell startup diagnostics use the existing `[compat] report_file` switch (off by default). Shell startup logs are capped at 256 KiB; verbose experimental hook and module tracing is disabled in release builds. Maintenance logs remain independent. See [report guide](../debugging/report-file.md) and [storage layout](../development/storage-layout.md).

The independent OpenOrbis implementation replaces the former SDK-dependent build. CI builds both PRXs, refreshes the companion's bundled game PRX and checksum, builds the PKG and publishes version metadata and individual checksum sidecars. The selected public versions are 4.0.3 and 1.03. No strict runtime app-to-plugin version lock is required. See [CI and releases](../development/ci-and-releases.md).

## Validation

User-reported console results accumulated during development, not a new independent test of the final CI artifacts:

- GoldHEN: installation, game capture, Shell Feed, manual BinLoader notification, maintenance, timestamp migration and local update notices passed.
- nexHEN: fresh installation, game capture, Shell Feed, app-assisted BinLoader activation, maintenance and update notices passed. Automatic Shell Feed startup after reboot and nexHEN activation has also been confirmed by the user.
- ps4HEN: fresh installation, detection and game capture passed; Shell Feed uses manual payload delivery; a separate manual-start regression result is not recorded here.
- Merged 80: 13/13 update-state regression tests passed, including startup speed, timestamp consolidation, no root recreation, cooldown behaviour and capture.
- Merged 81: 12/12 cleanup regression tests passed, including report opt-out/opt-in, both capture paths, both local update notices and unchanged startup/maintenance behaviour.
- Earlier package cleanup tests: 9/9 passed, including preservation of unrelated packages and failed-download safety.

Remaining coverage: PS4 Pro regression for the unified release and verification of the final CI-generated assets and published update endpoints. Historical hardware results and known title limitations are in the [main README](../guides/installation.md#tested-on). The final release assets have not been built or published in this documentation revision.
