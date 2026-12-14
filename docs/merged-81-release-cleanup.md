# Merged 81 release cleanup

Baseline: merged 80 update-state. User confirmed all 13 update-state tests and fresh installations on NexHEN and ps4HEN; GoldHEN was previously tested. Merged 81 hardware regression: all 12 user-reported tests passed.

- CI checks matching game/Shell versions and companion version format on all builds.
- Shell startup diagnostics read [compat] report_file before module discovery. Default off; existing runtime report reload remains. Release hook trace and per-module census output disabled. Startup diagnostic file uses native kernel I/O and stops appending at 256 KiB; pre-existing oversized logs are preserved. Legacy filename retained for maintenance compatibility.
- Existing game and Shell compatibility reports already use report_file. Maintenance transaction log remains independent to preserve approved maintenance diagnostics. Developer UDP logging and update_base_url remain unchanged.
- Public versions remain 4.0.3 / 1.03 as the selected public release versions. Strict cross-component compatibility enforcement is not added here.
- Game release and Shell release/debug builds succeeded; timestamp tests, version guard positive/negative tests and payload checksum passed. Final companion PKG and release assets will be built by CI; see the release validation record.
