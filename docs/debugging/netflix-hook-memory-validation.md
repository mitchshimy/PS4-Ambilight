# Netflix: executable library mappings rejected by live hooks

Investigation and console validation, 2026-12-12. Plugin 4.0.3 compatibility build, based on `8e50f8b`. This is a historical debugging reference, not an instruction to disable memory safeguards.

## Symptoms and isolation

Netflix (`CUSA00127`) streamed correctly with 4.0.0, crashed with 4.0.2, and launched without lighting with the original 4.0.3. The latter stopped after the notification “Checking the video hooks next.” Both menus and playback failed. Disabling Neo driver selection and Shell Feed did not help; YouTube and normal games still worked. The exact cause of the 4.0.2 crash was not established.

With `[compat] report_file=1`, the load log showed successful module enumeration, library loading and symbol resolution. The first required live hook (`sceVideoOutRegisterBuffers`) returned `rc=-1 installed=0 stolen=0`, followed by `STOP: required hook failed; exit title, do not hot unload`. The zero stolen count alone did not identify a relocation failure: cleanup can clear it.

## Diagnostic sequence

1. First instrumented build: `stage=enter`, region `800448000-800460000`, protection `5`, no target bytes recorded. This narrowed the failure to entry validation.
2. Second instrumented build: `stage=region-uncommitted`, target `800453620`, length 32, `committed=0 flags=1 type=0`. The raw response named `libSceVideoOut.sprx`. The target and requested length fit inside the reported region, and protection was CPU read/execute.
3. Compatibility build: all four hooks installed, including mappings with commitment bit clear. The [successful console log](evidence/netflix-compatibility-loadlog.txt) preserves the complete recorded evidence.

The raw flag byte was `0x01` in Netflix and `0x11` in the two comparison titles; the latter had `isCommitted=1`. Both used protection `0x05`, type 0, and named graphics libraries. This establishes that the blanket commitment requirement rejected a usable executable mapping on the tested console. It does not establish the semantics of every kernel mapping or firmware.

## Implemented fix and safeguards

See `plugin/source/ambient_hook_ps4.c`, function `region()`. The exception for `isCommitted=0` requires flexible memory, not direct/stack/pooled memory, type 0, exactly CPU read/execute protection, and a bounded, terminated name ending in `.sprx`. Query success, nonzero length, overflow checks and region bounds remain mandatory. Entry still checks RX permissions. The existing relocation, quiescence, patching and protection restoration paths remain in place. There is no Netflix title-ID bypass and no change to capture algorithms or driver selection.

The diagnostic fields in `ambient_hook.h`, `ambient_hook.c`, `ambient_hook_ps4.c` and `main.c` retain failure stage, kernel result where available, region details, raw query bytes and target bytes when validated. Required hook failure also produces a native notification. Do not interpret the diagnostic `trampoline` value as an address: it is a length.

## Verified outcome

Netflix hooks 0–3 all returned `rc=0 installed=1 stage=complete`, relocating 14, 15, 14 and 17 bytes respectively. All five threads started. Netflix registered two buffers, format `0x80000000`; at T+60 it had 3,581 Gnm flips and 1,556 sampler passes with zero guard rejects. Gnm and workload counts are not independent frame totals. The two comparison titles also installed all four hooks and captured recognized formats.

The initial compatibility checklist passed 14/14, including menu/movie lighting, colour accuracy, relaunch, reporting off, YouTube, game capture and Shell Feed. Subsequent user-reported cross-HEN results:

| Test | NexHEN base | GoldHEN base | ps4HEN base | PS4 Pro external |
|---|---|---|---|---|
| Launch without crash | PASS (initial checklist) | PASS | PASS | PENDING |
| Netflix menu | PASS | PASS | PASS | PENDING |
| Netflix movie | PASS | PASS | PASS | PENDING |
| Netflix relaunch | PASS | Not separately recorded | Not separately recorded | Not separately recorded |
| YouTube | PASS | PASS | PASS | PENDING |
| Normal game | PASS | PASS | PASS | PENDING |
| Reporting disabled | PASS | PASS | PASS | Not separately recorded |
| Shell Feed | PASS | PASS | Unsupported | Not separately recorded |
| Neo driver enabled | Not applicable | Not applicable | Not applicable | PENDING |

Cross-HEN checklist: 20/20 base tests passed; all six external Pro tests remain pending (including no crashes or capture regressions). Exact firmware and HEN versions were not recorded in these results. The supplied detailed log is from NexHEN on a base PS4; other HEN outcomes are tester reports, not independently logged here.

Tested PRX SHA-256: `e29d13dedd07f6b56d9abedaf3c0b2cc8187ad3a357bbda8995b90ae3597b35c`. The tested binary retains version 4.0.3 and build marker `8e50f8b`; a later rebuild may have a different marker and hash. Existing host tests passed for that build, but do not directly cover this PS4-specific mapping exception.

## Future triage

Close the affected title, enable `[compat] report_file=1` in `/data/ps4-ambilight/ps4_ambient_light.ini`, archive the previous log and relaunch. Retrieve `/data/ps4-ambilight/ps4_ambient_loadlog.txt` after 30–60 seconds. Compare a working title and the last known-good plugin under the same HEN/configuration. Check the last completed stage, required hook result, region bounds, permissions, flags and library name before changing capture or network settings. If hooks succeed, move on to buffer registration, flips, sampler passes and guard rejects. Never hot-unload after a required-hook failure; exit the title. Restore the user's reporting setting after testing.

Keep this narrow exception unless new evidence warrants changing it. Do not globally remove commitment or RX checks. Future work: direct automated tests of the mapping predicate, PS4 Pro validation, and a separate production release decision about verbose diagnostics and version/checksum updates.
