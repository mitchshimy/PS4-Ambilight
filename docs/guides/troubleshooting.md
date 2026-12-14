# Troubleshooting and game reports

[Back to README](../../README.md) · [Documentation index](../README.md)

## Help

The companion app Help QR code opens the root README Help section, which links here for detailed troubleshooting.

**GoldHEN: Home says "Plugin loader is off", or nothing happens in any game.**
GoldHEN's plugin loader is a separate switch from the plugin's own `plugins.ini` entry, and with it
off GoldHEN loads no plugins for any game. Home reads the switch from GoldHEN's own settings file
(`/data/GoldHEN/config.ini`, `PluginLoader_Enabled` under `[PluginLoader]`) and, when it's off, puts
that first: Install, Update and Test Strip wait until it's on. Turn it on under **Settings**,
**★ GoldHEN ★**, **Plugin Settings**, **Enable Plugins Loader**. GoldHEN won't change it while a game
or app is running, and the companion app counts as one, so close the app first. The Home button for
this does exactly that, and Home picks the change up within a couple of seconds of you coming back.
The app only reads that file and never edits it: GoldHEN keeps the live value in memory, so editing
the file by hand doesn't turn the loader on and GoldHEN's menu would still show it off. If Home
never mentions the loader and a game still shows nothing, the settings file may not have that entry
(an older GoldHEN): Home only acts when the file says the loader is off. Check the switch in
GoldHEN's menu, and if the plugin still doesn't load after turning it on, restart GoldHEN.

**nexHEN or ps4HEN: the plugin is not enabled.**
Use **Enable** on Home to register the installed plugin. If registration fails, check nexHEN's
Plugin Autoload page or ps4HEN's native Plugin Manager, respectively, and retry. GoldHEN's
Plugin Loader switch does not apply to these HENs.

**The strip stays completely dark.**
Re-check `wled_host` and `wled_port` under **Set up**. Confirm WLED's realtime UDP listener is
reachable from the PS4's subnet: no client isolation between them, and no firewall dropping UDP
4048. Press **Test Strip** first, because it shows whether the problem is reaching WLED at all or
something specific to capturing a game.

**Colors land on the wrong LEDs, or look rotated or scrambled.**
Revisit `led_start_corner`, `led_direction` and `color_order` together, see
[LED strip layout](wled-setup.md#led-strip-layout). Getting one of them wrong usually makes the others look
wrong too. `led_offset` is the right tool for a simple fixed rotation, once those three are
correct.

**A game crashes as soon as the plugin is enabled, or one title's strip stays dark while others
work.**
Mortal Kombat 11 did both before v3.9: its display buffers are GPU-only and the CPU may not read
them. The plugin now asks the console first and, for a buffer like that, allows the read, so
update to the latest plugin release. If another title still does it, [report it](troubleshooting.md#reporting-a-game).
The report file shows how far the plugin got. More in
[`docs/debugging/gpu-only-buffers.md`](../debugging/gpu-only-buffers.md).

**Colors look badly wrong in an HDR title, not just slightly off.**
Make sure you're on the latest plugin release, then see
[HDR and pixel formats](configuration.md#hdr-and-pixel-formats).

**Black bars or overscan are being sampled as picture content.**
This should correct itself within `auto_letterbox_stability_frames` re-checks once
`auto_letterbox_enabled` is on, which is the default. If it still happens, raise
`auto_letterbox_threshold` slightly when the bars aren't pure black (it is **Bar threshold** in
the companion app, shown as a percent). If it reacts too slowly to a bar appearing, shorten
`auto_letterbox_check_interval_frames` in the ini.

**The strip sticks on one color after I quit a game, the companion app crashes on close, or I
see an occasional flash of an unrelated color.**
All three were fixed in older releases, so update the plugin from **Home** and install the latest
companion app. The flash was WLED's own realtime-timeout color firing during a brief gap in
packets. The plugin now resends the last good color once a second, so that timeout can't fire.
Details are in the [Changelog](../../CHANGELOG.md).

**There is stutter while the light is active.**
It shouldn't happen by design. Sampling runs on its own worker thread, off the game's
render/flip hook, so a slow pass can't stall frame submission. If you do see stutter tied to
enabling the plugin, please report it.

**Test Strip is missing from Home.**
It only shows when nothing is waiting. If the plugin, or the shell feed with its switch on, needs
installing, updating, repairing or enabling, the button on Home does that instead, and Test Strip
comes back once it's done. Turning the Shell feed switch off removes its part of that check.

**Autoload at boot won't turn on.**
On GoldHEN and nexHEN, pressing the row says what is missing, in this order: the Shell feed switch is off, the plugin
isn't installed or isn't enabled, or the shell feed files aren't installed yet. Fix that from
**Home**, then press it again. Disabling autoload does not stop an already running payload. On nexHEN, use Toolbox if the companion cannot update the registry.

**The strip flickers between two sources while the companion app is open.**
That was the app and the shell feed both sending. With the Shell feed switch on, the app claims the
strip while Set up, Customization or Test Strip is sending and lets go when you leave or press the
PS button. The shell feed keeps running until you save the switch off, so if you turn it off and
the strip flickers, press **Save setup**. Update the app if it still happens, and
[report it](https://github.com/mitchshimy/PS4-Ambilight/issues).

**Home's button shows the wrong state**, for example **Install** after you already installed.
Fully close and reopen the companion app. A stale in-memory state from before an update can look
like this until the app restarts.

**Installation or an update from Home fails.**
The game plugin is bundled with the companion; Shell feed files are downloaded separately.
Retry the action shown on Home. If necessary, use the matching files from [Releases](https://github.com/mitchshimy/PS4-Ambilight/releases)
and the paths in [Configuration](configuration.md#configuration). Missing files are reported rather than silently repaired.


## Reporting a game

One person can't test the whole PS4 library, so game reports are what grows the list of titles
that work. The plugin (v3.9.1 and later) can write a short text file about a game, so you don't
need a debug build or a network capture. It is **off by default**.

1. Add this to the end of `/data/ps4-ambilight/ps4_ambient_light.ini`. If the file already has a `[compat]`
   section, put the second line in that one:

   ```
   [compat]
   report_file=1
   ```

2. Start the game and play for a minute.
3. Copy `/data/ps4-ambilight/reports/ps4_ambient_report_<TITLEID>.txt` off the console (using an FTP server available on your HEN).
4. Open a [Game report](https://github.com/mitchshimy/PS4-Ambilight/issues/new?template=title-report.yml), say whether it works, the
   strip stays dark, or the game crashed, and paste the file in.

The file lists the plugin version, the title, how far the plugin got, the pixel format, what
the buffer guard and remap did, the console model, and which picture layout fits (a PS4 Pro question). It has no personal data in it: no WLED address and nothing from
your ini. It is written when something changes, so even a game that crashes straight away leaves
a file. If there is no file at all with the line in place, the plugin never hooked that game, and
that is worth saying in the report. Shell Feed reports and bounded startup diagnostics also respect this setting. Maintenance transaction logs are independent. Each line is explained in
[`docs/debugging/report-file.md`](../debugging/report-file.md).

