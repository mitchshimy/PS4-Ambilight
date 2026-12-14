# Configuration reference

[Back to README](../../README.md) · [Documentation index](../README.md)

## Configuration

Shared settings, reports, claim files and the Shell feed PRX live in `/data/ps4-ambilight/`.
The game plugin and startup payload use the active HEN's own directories:

| HEN | Game plugin directory | Plugin registry | Shell feed payload directory |
|---|---|---|---|
| GoldHEN | `/data/GoldHEN/plugins` | `/data/GoldHEN/plugins.ini` | `/data/payloads` |
| nexHEN | `/data/nexHEN/plugins` | `/data/nexHEN/plugins.ini` | `/data/nexHEN/payloads` |
| ps4HEN | `/data/hen/plugins` | `/data/hen/plugins.ini` | Not managed; external payload delivery |

The game plugin is `ps4_ambient_light.prx`; the optional Shell feed files are
`/data/ps4-ambilight/ps4_shell_feed.prx` and `ps4-ambilight.bin` in the payload directory above.

Copy `plugin/config/ps4_ambient_light.ini` to `/data/ps4-ambilight/ps4_ambient_light.ini` on the console (or
edit it live from the companion app) and set `wled_host` and `wled_port` to your WLED controller,
plus your strip's per-edge LED counts under `[layout]`. The plugin re-reads the file while a game
runs, see `config_reload_check_seconds` under [Timing](configuration.md#timing).

### Percentages in the companion app vs. the ini

Some settings show up as percentages on the companion app's Customization screen but are plain
numbers in `ps4_ambient_light.ini`. That's display only: the app converts what you type into the
raw value before saving, and the ini and the plugin only ever see the raw value. It exists
because "100%" is easier to reason about than "255".

| Companion app shows | ini key | ini value |
|---|---|---|
| Brightness, `0%`-`100%` | `brightness` | `0`-`255` (100% = 255) |
| Bar threshold, `0%`-`100%` | `auto_letterbox_threshold` | `0`-`255` |
| Black threshold, `0%`-`100%` | `dark_threshold` | `0`-`255` |
| Saturation, Contrast, e.g. `+20%` | `saturation`, `contrast` | same number (`-100`-`100`) |
| Black/White level, RGB balance, Gamma R/G/B | `black_level`, `white_level`, `brightness_r/g/b`, `gamma_r/g/b` | same number |

Only the first three rows are actually rescaled. The rest are already percentages in the ini and
just get a `%` sign in the app.

If you also edit the same file by hand, keep in mind that the app only has whole percents to work
with, so a 0-255 value can't always round-trip exactly. `brightness=200` shows as `78%`, and if
you then change it in the app it's saved as `199`. Values you don't touch are saved exactly as
they were loaded.

### Screen sampling and picture tuning

These belong to a preset (see [Game and Movie presets](configuration.md#game-and-movie-presets)), so they sit in
`[preset_game]` and `[preset_movie]`. `color_order` is the exception: it describes your strip, so
it stays under `[color]`. An ini from before v3.8 has them under `[layout]` and `[color]` and
still works.

- **`auto_letterbox_enabled`** (default `true`): detects black letterbox and pillarbox bars and
  insets sampling to stay off them, per edge independently (so a status bar rendered only along
  the top is handled without also cropping the other three edges). This is the *only* sampling
  inset the plugin applies. There is no manual margin setting. Leave it on unless you have a
  specific reason to sample every pixel unconditionally, for example a game that renders genuine
  near-black content flush against the edge, which this could misdetect as a bar.
- **`auto_letterbox_threshold`** (0-255, default 18): a probed pixel counts as part of a black bar
  if every channel is below this.
- **`auto_letterbox_stability_frames`** (default 3, hand-edit only, not shown in the companion
  app): how many consecutive matching detections are needed before a newly detected border is
  applied. Higher is slower to react to a real letterbox appearing, but more resistant to a
  one-frame flicker (a bright flash, a transient bad read) causing a visible snap in the LED
  geometry.
- **`auto_letterbox_check_interval_frames`** (default 15, about 2x a second at the default 30 Hz
  `update_frequency_hz`; hand-edit only): how many sample-thread passes to wait between
  re-checks. Each check probes each edge inward (up to 180 px from top and bottom, 320 px from
  left and right) with several tiled reads per line, so it isn't free. Raise it if
  `update_frequency_hz` is high and CPU headroom is tight.
- **`scan_depth`** (0-4, default 1): sample radius per zone. Each zone averages a
  `(2×scan_depth+1)²` pixel block. Higher smooths out noise at the cost of more CPU per frame.
  Values above 4 are rejected and the default is kept.
- **`brightness`** (0-255): global scale, 255 = unchanged.
- **`gamma`**: must be exactly one of `1.0 1.4 1.8 2.0 2.2 2.4 2.6 2.8` (precomputed lookup
  tables; no other value is accepted).
- **`saturation`** (-100 to 100, 0 = unchanged): -100 is grayscale, +100 doubles the color
  intensity. That's the cap because the result is clamped to 0-255 per channel, so past +100
  most vivid colors just clip and stop looking different. A higher value in the ini is clamped to
  100.
- **`black_level` / `white_level`** (0-100, percent): a levels adjustment. Anything at or below
  `black_level` becomes 0, anything at or above `white_level` becomes 255, and the rest stretches
  to fill the gap. The defaults (0, 100) are a no-op.
- **`dark_threshold`** (0-255, default 0): if a zone's brightest channel drops below this, that
  zone is forced fully black instead of showing a faint, noisy near-black color. It has built-in
  hysteresis (the zone must rise 10 above the threshold before turning back on), so it won't
  flicker on scenes that hover right at the line. `0` disables it entirely.
- **`contrast`** (-100 to 100, 0 = unchanged): stretches or shrinks each channel around mid-grey
  (128), the same idea as saturation but applied to brightness instead of hue. Capped at 100
  (2x), where half the tonal range already clips to black or white, and a higher ini value is
  clamped. Negative values lift blacks toward grey, so the strip stays dimly lit on dark scenes.
- **`brightness_r/g/b`** (0-500, 100 = unchanged): per-channel brightness, multiplying with the
  single `brightness` above rather than replacing it.
- **`gamma_r/g/b`** (10-500, 100 = unchanged): per-channel gamma, independent of the fixed
  8-preset `gamma` above and applied *per sampled pixel*, before zone-averaging (so one stray
  bright pixel in an otherwise-dark zone gets gamma-crushed before it can skew the average).

**Note the scale mismatch.** `contrast`, `brightness_r/g/b` and `gamma_r/g/b` use a "100 =
unchanged" percent convention, while `brightness` and `saturation` just above them use "0 =
unchanged". This is intentional, not a typo in the ini, and the shipped default file calls it out
too.

### Timing

`update_frequency_hz` and `config_reload_check_seconds` are under `[timing]`. `smoothing_enabled`
and `settling_time_ms` belong to a preset and sit in `[preset_game]` and `[preset_movie]`:

- **`update_frequency_hz`**: how many times per second to sample and send color (default 30).
- **`smoothing_enabled`** / **`settling_time_ms`**: blends each new sample with the previous one
  over roughly `settling_time_ms` instead of snapping instantly, to reduce flicker on fast scene
  cuts. `smoothing_enabled=false` sends raw samples as they are. The companion app's
  Customization screen also offers a **Smoothing preset** picker (Off, Responsive, Balanced,
  Smooth) as a convenience over these two. It is a UI-only shortcut that writes canonical values
  into them (50/50/200/500 ms), not a separate ini key.
- **`config_reload_check_seconds`**: how often, in seconds, the plugin re-reads the ini *while a
  game is running* and applies changes live (default 5). `0` reverts to the original v2.0 behavior of reading
  the file once, at plugin load, only.

### Game and Movie presets

The ini holds two complete sets of picture and motion settings, `[preset_game]` and
`[preset_movie]`, and `[presets] active=` says which one runs. Movie is tuned for film: sampling
depth 4, 80% brightness, gamma 2.4 and 200 ms of smoothing. Game uses depth 2, gamma 2.2 and
50 ms so flashes and camera moves aren't dulled. Netflix and YouTube run Movie by themselves
whatever `active` says, matched by title ID against `plugin/include/media_titles.h` (to add an
app, put its ID there and rebuild the plugin). The companion app's Customization screen edits
whichever preset is selected, and its Reset button puts that preset back to its shipped values.

A preset is everything the Customization screen shows. It never includes the WLED address, LED
layout, color order, update rate or reload interval. Those are stored once, in `[network]`,
`[layout]`, `[color]` and `[timing]`. Turn WLED's own color gamma off for the DDP stream, or it
stacks with the preset's gamma. The plugin and companion app go together: app and plugin from
v3.8 on both use this layout, and an older plugin doesn't read the presets.

### HDR and pixel formats

The plugin reads the console's actual active pixel format at runtime rather than assuming one,
and only decodes formats it has explicit unpack logic for. An unrecognized format means it stops
sending color for that title instead of guessing and showing wrong colors.

Standard SDR formats have been supported since v1.0. HDR support (pixel format `0x80002200`,
`A8B8G8R8_SRGB`) came in two steps: real decode support for the HDR-off case in v2.7, then live
HDR/SDR auto-detection confirmed on real hardware in v2.7.2. Two titles needed more:

- **YouTube with HDR on** registers the PQ format `0x88740000` but draws 8-bit ARGB while it
  plays SDR video. Since v3.5 the plugin checks the pixels every frame and picks the right
  decode, see [`docs/debugging/youtube-hdr-8bit.md`](../debugging/youtube-hdr-8bit.md).
- **HITMAN 3 and RDR2** use `0x80002200` for both HDR modes. Since v3.6 the plugin picks the
  decode from the first frame with picture data instead of after up to a minute, see
  [`docs/debugging/hdr2200-alpha-detection.md`](../debugging/hdr2200-alpha-detection.md).

If colors look completely wrong (not just "a bit off") in a specific HDR title, updating to the
latest plugin release is the first thing to try.

### Notifications

The plugin and the shell feed put short messages in the console's notification bar for things
that would otherwise fail silently: no `wled_host` set, an ini value that was ignored, the plugin
being unable to read a game's screen, the shell feed starting, pausing or being unable to start,
and so on. To silence the informational ones, add this to the end of `/data/ps4-ambilight/ps4_ambient_light.ini`:

```
[notifications]
enabled=false
```

It is **on by default** and not in the shipped ini. Some messages are sent whatever it says,
because the strip can't work without them or you'd be misled: no WLED address (for the plugin and
the shell feed, and a note when one is set), an ini value that was ignored or an ini that couldn't
be read, and debug logging left on. The companion app has a Notifications switch on Set up, under Shell feed, that sets this (it writes the section only once it is off, or when the file already has it, so a fresh ini doesn't grow one). The companion app's own messages follow the same switch. As with the
other switches in this file, `on`, `true` and `1` are on and any other word is off.

### Companion app controls

| Input | Action |
|---|---|
| D-Pad | Move between fields and cards; scroll a screen |
| **✕ Cross** | Select a highlighted item, open the on-screen keyboard for a text field, or cycle an enum value one step |
| **L1 / R1** | Nudge a focused number up or down directly, without opening the keyboard |
| **○ Circle** | Back a screen |
| **△ Triangle** (Help screen only) | Open the QR code linking back to [Help](../../README.md#help) |
| **Options** | Save and quit, from anywhere |

