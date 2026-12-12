# NexHEN: non-CUSA homebrew plugin loading

Investigation, 2026-12-12. Tested on base PS4; NexHEN daemon v1.05 build 63. This is an open loader compatibility issue, not a new Ambilight capture fix.

## Console observations

Lapy's PS4 Player (`LAPY20002`, 01.08) streams colors through the game plugin on GoldHEN and ps4HEN. On NexHEN it produces neither startup notifications nor a load log, even with reporting and notifications enabled, after a full reboot and relaunch. Netflix and a normal game still work on NexHEN. Explicitly assigning the plugin to Lapy with `?autoload` did not help. The tester also tried their other non-CUSA homebrew applications on NexHEN; none showed game-plugin startup activity.

| Application / path | GoldHEN | NexHEN | ps4HEN |
|---|---|---|---|
| Lapy, game plugin | Captures | No startup or capture | Captures (tester report) |
| Itemzflow, game plugin | Starts, reports video library failure | No notification | Not tested |
| Itemzflow, Shell Feed | Application colors captured (tester report) | Application colors captured | Not tested |
| Lapy, Shell Feed | No usable capture reported | No usable capture reported | Not tested |

Shell Feed captures the actual changing application colors in compatible homebrew, not merely the previous Home screen colors. Other tested homebrew also uses this path. The exact rendering distinction that prevents Shell Feed from capturing Lapy has not been established. Do not assume every homebrew supports either capture path.

## Diagnostic evidence

Temporary D1 build (`4.0.3`, `da9b30a`) added early checkpoints independent of the reporting setting. On GoldHEN, all nine early log lines appeared, from `module_start` through startup notification. The normal log records all four hooks installed, two buffers, SDR `0x80000000`, and at T+10s 421 workload flips, one VideoOut flip, 290 sampler passes and zero guard rejects. See [early log](evidence/lapy-goldhen-earlylog.txt) and [load log](evidence/lapy-goldhen-loadlog.txt).

On NexHEN neither log appeared. The [isolated daemon excerpt](evidence/lapy-nexhen-daemon.txt) detects LAPY20002 for cheats but records no plugin injection. An earlier mixed-application daemon log reported successful entry for PID 83 without a title ID; the tester had opened multiple applications, so it cannot establish that Lapy was injected. Missing early logs alone do not prove entry was never invoked.

The explicit configuration tested was:

```ini
[DEFAULT]
[LAPY20002]
/data/nexHEN/plugins/ps4_ambient_light.prx?autoload
```

## Source findings

In the supplied `nexHEN-main.zip`, under `source/daemon/source/`:

- `plugin_early_load.cpp:1046–1048` calls `start_early_load(info)` only for a positive process ID and a title starting with `CUSA` or `PPSA`.
- `plugins.cpp:43–66` defines `game_prefix = "CUSA"` for `__ORBIS__`; `find_game()` requires a positive PID and that prefix. The regular and manual loading paths use this function.
- `plugins.cpp:440–442` filters title enumeration by valid ID, excludes `NPXS`, and requires `game_prefix`.

These restrictions explain why a title rule alone cannot make a non-CUSA title eligible through those paths. The archive has not been proven identical to the installed daemon binary. The cross-title and cross-HEN observations strongly support this diagnosis; a patched NexHEN build has not yet been tested.

## Resolution status and follow-up

No Ambilight runtime change is required by the available evidence. Preserve the existing Lapy lag-1 fix (`a114cb3`, `plugin/include/lag_titles.h`) and Netflix mapping validation fix. D1 is diagnostic-only and is not part of this production tree. A separate NexHEN change should recognize eligible homebrew in early, regular and manual loading and title enumeration, respecting plugin rules and retaining system-process exclusions. Do not simply remove all title/process safeguards. Validate Lapy capture, Itemzflow startup (capture is not expected through its game plugin based on current evidence), other custom IDs, normal games, Netflix, Shell Feed handoff and system exclusions. PS4 Pro and patched-loader validation remain pending.
