**Current release:** [v4.0.3 / companion v1.03 guide and validation](release-notes/multi-hen-v4.0.3.md) · [Storage layout](development/storage-layout.md) · [Update notices](development/plugin-update-notices.md).

# Docs

Start with [architecture](architecture.md) if you want to know how it fits together,
or [history](history.md) if you want to know how it got here.

## User guides

- [Installation and compatibility](guides/installation.md)
- [WLED setup](guides/wled-setup.md)
- [Configuration reference](guides/configuration.md)
- [Troubleshooting and game reports](guides/troubleshooting.md)
- [Technical reference](development/readme-technical-reference.md)

## Understanding it

- [architecture](architecture.md): plugin, companion app, shell feed, why they're separate
- [history](history.md): how the project evolved, version by version
- [release-notes](release-notes/): the full text of every changelog entry, before it was cut down to one line
- [sampling-zones](sampling-zones.md): LED geometry and how pixels are chosen
- [configuration-history](configuration-history.md): ini keys added, removed, changed
- [code-comments](code-comments.md): the full text of every code comment that was longer than two
  lines, moved out of the source; the code keeps a short note and a pointer.

Historical release notes, comment archives and debugging write-ups describe the builds tested at the time; they are not current installation or build instructions. See [multi-HEN integration](development/multi-hen-integration.md) for the current architecture and validation status.

## Debugging write-ups

- [Netflix hook memory validation](debugging/netflix-hook-memory-validation.md): executable SPRX mappings with a clear commitment bit, diagnostic trail and cross-HEN validation.

Investigations with the evidence and the wrong turns left in.

- [framebuffer-flicker](debugging/framebuffer-flicker.md): the v3.3 flicker and
  load-screen flashes
- [buffer-selection](debugging/buffer-selection.md): why a slot from one or two flips back
  is read
- [sample-lag-and-boot-flash](debugging/sample-lag-and-boot-flash.md): Red Dead
  Redemption at 58 fps, a lag setting that did nothing, and the boot flash lag 2 showed
- [videoout-hooks](debugging/videoout-hooks.md): the three flip hooks, and the title
  that never lit up
- [wled-heartbeat](debugging/wled-heartbeat.md): WLED's realtime timeout and the
  once-a-second resend
- [filesystem-stalls](debugging/filesystem-stalls.md): why a stuck filesystem made WLED fall back to its own color, and how
  the senders no longer wait on it.
- [launch-gap-test](debugging/launch-gap-test.md): the 3.2 s of silence after a game's launch
  screen, how it was measured, and the `fg=1` latch that closed it
- [foreground-handoff-measurement](debugging/foreground-handoff-measurement.md): the handoff
  events the launch-gap test builds on
- [shell-feed-foreground-gate](shell-feed-foreground-gate.md): the explicit `fg` bit the shell
  feed gates on
- [black-screen-shows-color](debugging/black-screen-shows-color.md): the smoothing bug,
  and a guard that got reverted
- [hdr-pixel-format](debugging/hdr-pixel-format.md): `0x80002200` and live HDR detection
- [youtube-hdr-8bit](debugging/youtube-hdr-8bit.md): 8-bit pixels under the PQ format ID
  with HDR on, and the per-frame alpha check
- [hdr2200-alpha-detection](debugging/hdr2200-alpha-detection.md): HITMAN 3 and RDR2 HDR
  or SDR from the alpha byte, 53 s down to the first frame
- [letterbox-detection](debugging/letterbox-detection.md): black bar detection, v2.9 to v3.4
- [letterbox-placement](debugging/letterbox-placement.md): zones sampling inside the bar,
  and the loading-screen flashes that the first fix caused
- [gpu-only-buffers](debugging/gpu-only-buffers.md): Mortal Kombat 11 crashing the game
  by reading a display buffer the CPU can't read, and the `mprotect` that fixed it
- [title-compatibility](debugging/title-compatibility.md): what's been seen on specific
  titles
- [report-file](debugging/report-file.md): the file the release build writes for a game,
  what each line means, and what it points to
- [ps4-pro-tiling](debugging/ps4-pro-tiling.md): the console model line and the base-vs-Neo
  tiling check, built so a PS4 Pro owner's report can settle whether the Pro needs another layout
- [neo-mode-gnm-driver](debugging/neo-mode-gnm-driver.md): titles that run in PS4 Pro mode load a
  different Gnm driver, and the plugin stopped before hooking them
- [capture-file](debugging/capture-file.md): a debug build can keep its debug packets in a file on the
  console, for a title tested away from a PC

## Development

- [orbis-gotchas](development/orbis-gotchas.md): console behavior that surprised us
- [companion-app-updater](development/companion-app-updater.md): how the self-updater
  works and broke
- [ci-and-releases](development/ci-and-releases.md): the current independent build and release workflow
- [testing](development/testing.md): telemetry, the tools, and the app's tests
- [local-install-testing](development/local-install-testing.md): trying the app's installer
  against your own PC instead of a GitHub release
- [tools](development/tools.md): what's in `tools/`
- [shell-feed-coordination](development/shell-feed-coordination.md): the `/data/ps4-ambilight/ps4_ambient_state`
  file, for anyone writing something that reads it

The changelog says what changed in one line. The release notes have the detail, and these say why.
