# Technical reference

[Documentation index](../README.md) · [Architecture](../architecture.md)

## How it works

Two programs: an independent game plugin that does the real-time work inside the game's process, and a
companion app for setup and testing. [`docs/architecture.md`](../architecture.md) covers why
it's split that way.

**Flip hooks.** The plugin hooks the calls a game uses to flip a frame
(`sceGnmSubmitAndFlipCommandBuffers`, `sceVideoOutSubmitFlip` and the `ForWorkload` variant) and
tracks which buffer slot is which. See
[`docs/debugging/videoout-hooks.md`](../debugging/videoout-hooks.md).

**Buffer selection.** The flip hooks fire at submit time, so the slot they report can be
half-drawn. The sampler reads the slot from two flips back instead (one was enough at 30 fps, not
at 58), waits for that history to exist before it samples anything, and re-reads a zone that
jumps in case the buffer changed under it. See
[`docs/debugging/buffer-selection.md`](../debugging/buffer-selection.md) and the investigations
behind it in [`framebuffer-flicker.md`](../debugging/framebuffer-flicker.md) and
[`sample-lag-and-boot-flash.md`](../debugging/sample-lag-and-boot-flash.md).

**Buffer readability.** Before every pass the plugin asks the kernel whether it may read the
buffer. A GPU-only buffer is made readable, and one that can't be read means the strip holds its
color instead of the game crashing. See
[`docs/debugging/gpu-only-buffers.md`](../debugging/gpu-only-buffers.md).

**Pixel formats and tiling.** It reads the console's active pixel format at runtime and only
decodes formats it has explicit unpack code for, including the console's tiled memory layout. See
`plugin/source/pixel_formats.c` and `tiling.c`.

**Sampling and color.** Zones along each edge, an automatic letterbox scan, then the gamma, level,
saturation and smoothing pipeline in `plugin/source/color_processing.c`.

**Network output.** DDP to WLED, default port 4048. If there's a gap with no valid frame, the last
color is resent once a second so WLED's realtime timeout doesn't fire. See
[`docs/debugging/wled-heartbeat.md`](../debugging/wled-heartbeat.md).

**Handing off to the shell screens.** The game plugin tells the shell feed over a loopback TCP connection (`127.0.0.1:47200`, see [shell-feed-coordination](shell-feed-coordination.md#the-loopback-lease)): one connection held open, a message only when the foreground bit changes, and a dead game is an EOF, so a crash cannot leave the strip claimed. The rest of this paragraph describes the claim-file fallback, used when no lease connection exists. The game plugin writes `/data/ps4-ambilight/ps4_ambient_state` from `g_isBackgrounded`: `fg=1` while the game title is foregrounded, `fg=0` while backgrounded. The one exception is a launch-only latch: `fg=1` is withheld until the game's first successful DDP send, so the shell feed keeps the strip through the launch screen instead of leaving a silent gap before the game's first frames. A title the plugin can't use never sends, so it stays `fg=0` and the shell feed keeps the strip (known, not yet tested on a console). The plugin also holds that first send while the frames it would send are black (some launch pictures are not in the game's own buffers), but only while the shell feed's `ps4_shell_alive` heartbeat shows it is running; with no shell feed it sends from the first frame. After that single event it does not infer ownership from DDP sends, output counters, flip counters, or sampler activity, and it writes only at startup/state transitions. The shell-feed reader gates on that explicit bit: `fg=1` means back off and `fg=0` means shell sending is allowed. It does not use sequence changes or a freshness timeout; after a valid record, read errors retain the last known state. A stale readable `fg=1` after a plugin crash remains a known limitation because this version does not yet add an unload/crash reset path. See
[`docs/shell-feed-foreground-gate.md`](../shell-feed-foreground-gate.md) and
[`docs/development/shell-feed-coordination.md`](shell-feed-coordination.md) for
the handoff protocol (and [`docs/debugging/launch-gap-test.md`](../debugging/launch-gap-test.md) for how the launch handoff was measured), including how the companion app claims the strip while it is sending, and
[`shell-feed/README.md`](../../shell-feed/README.md) for that module itself,
including its current build/hardware status and its firmware support list ([`shell-feed/docs/support-matrix.md`](../../shell-feed/docs/support-matrix.md)).

**Debugging.** `tools/` has the capture and decode scripts. A debug plugin build (`make DEBUG=1`)
sends telemetry to the `[dev]` address in the ini. The flicker write-up above shows how it's
used. For a quick look at a game without a debug build, use the [report file](../guides/troubleshooting.md#reporting-a-game).

More detail is in [`docs/`](../README.md): [history](../history.md),
[sampling zones](../sampling-zones.md), [HDR and pixel formats](../debugging/hdr-pixel-format.md),
[letterbox detection](../debugging/letterbox-detection.md),
[title notes](../debugging/title-compatibility.md), [testing](testing.md),
and [CI and releases](ci-and-releases.md).


## Building the plugin

Requires OpenOrbis PS4 Toolchain (`OO_PS4_TOOLCHAIN`), clang, lld, make and Python 3. No GoldHEN SDK is required.

```sh
make
make -C shell-feed
python3 tools/sync_bundled_plugin.py build/game/ps4_ambient_light.prx
```

Outputs: `build/game/ps4_ambient_light.prx` and `shell-feed/build/ps4_shell_feed.prx`. `DEBUG=1` adds debug symbols and uses separate output directories; debug builds enable diagnostic functionality; release builds omit debug-only flags. CI builds the same sources and embeds the fresh game PRX in the companion package.


## Building the companion app

See [`companion-app/README.md`](../../companion-app/README.md) for its build steps and design notes. Its
PC tests are listed in [`docs/development/testing.md`](testing.md), and
[`docs/development/local-install-testing.md`](local-install-testing.md) covers
testing the installer against a local server instead of a GitHub release.


## Layout

```
PS4-Ambilight/
├── plugin/            # the independent game plugin (runs on the PS4, hooks the video-out path)
│   ├── source/          # main.c + supporting modules (gamma, network, tiling, hooks, report, ...)
│   ├── include/         # ambient_internal.h, config.h and the other headers
│   ├── config/          # default ps4_ambient_light.ini
│   └── Makefile
├── common/             # plugin_common.{h,c}: shared cross-HEN helpers this build needs
├── shell-feed/         # optional second plugin: lights the strip from the PS4's own screens
├── payloads/           # shipped ps4-ambilight.bin + checksum (loader source stays in a separate repo)
├── companion-app/      # standalone PS4 homebrew app: on-console settings UI + live preview
│   ├── source/, include/, assets/, sce_sys/, sce_module/
│   └── tools/           # ui_preview (Home, Set up and Help to PNG on a PC), ui_scroll_check (cached scroll layer vs direct render)
├── tools/               # PC-side Python/C helper scripts for capture, verification and
│                        # serve_local_release.py (a local stand-in for a GitHub release)
├── docs/                # architecture, history, release notes, debugging write-ups, dev notes
├── crt/                 # independent PRX startup
├── third_party/         # instruction decoder and licence
├── .github/             # CI workflow and the Game report issue form
├── CHANGELOG.md
├── LICENSE
└── .gitignore
```

