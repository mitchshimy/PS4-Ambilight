# Console storage layout

All paths below are relative to `/data/ps4-ambilight/`, unless noted.

| Path | Purpose |
|---|---|
| `ps4_ambient_light.ini` | Shared configuration |
| `ps4_ambient_state` | Live coordination fallback |
| `ps4_shell_feed.prx` | Installed Shell Feed |
| `reports/` | Compatibility reports |
| `reports/debug/` | Load and Shell startup logs |
| `reports/captures/` | Debug capture dumps |
| `reports/diagnostics/` | Historical diagnostics and maintenance log |
| `state/` | Version markers and update timestamps |
| `cache/` | Shell installation staging |

The heartbeat `/data/ps4_shell_alive`, manual disable flag, configuration and live coordination paths remain unchanged. Version-marker mirrors remain at the root for compatibility. HEN-specific installed plugin, payload and package directories are not relocated.

## Startup maintenance

The companion prioritizes its background app update check. If an update is known, maintenance is deferred even if declined. Otherwise it can run on Home after the app check resolves or a five-second Home wait budget expires. Navigation cancels pending maintenance for the session. A late network result may still show an update prompt after maintenance. There is no separate checking screen.

Recognized legacy reports, including numeric `.legacy-N` names, are moved using native kernel file operations. A native progress dialogue must be available before mutations. The implementation prefers rename, falls back to verified copy, removes byte-identical duplicates and preserves distinct historical copies. Unknown or inaccessible files are not deliberately removed. The dialogue targets at least three seconds. See [implementation history](../merged-80-maintenance.md). Concurrent report writers are not locked.

## Update timestamps

The game and Shell Feed workers migrate their own `update-game.time`, `update-game-attempt.time`, `update-shell.time` and `update-shell-attempt.time` into `state/`, preserving the newest valid value. Valid obsolete root copies are removed; invalid or inaccessible copies are retained. Updated workers write only to `state/`. Older loaded PRXs can recreate root files. The successful-check cooldown is 24 hours; retry attempts are throttled to one hour. To force a test, stop old workers and remove both root and state copies of the relevant timestamps before restarting.

## Reports

`[compat] report_file=1` enables game and Shell compatibility reports and Shell startup diagnostics; `0` disables them. Shell startup logs stop appending at 256 KiB; existing oversized logs are preserved. Debug-only capture and verbose release tracing remain disabled in release builds. The maintenance transaction log is independent of report opt-in.
