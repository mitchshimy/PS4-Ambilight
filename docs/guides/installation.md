# Installation and compatibility

[Back to README](../../README.md) · [Documentation index](../README.md)

## What you need

- A PS4 running GoldHEN, nexHEN or ps4HEN
- A WLED controller with an LED strip, on the same network as the PS4
- The companion app `.pkg` from [Releases](https://github.com/mitchshimy/PS4-Ambilight/releases)

That is all the hardware: the WLED controller and the strip.

The [shell feed](installation.md#shell-feed-optional), which lights the strip outside games too, is optional and
installs from the same app.

> [!IMPORTANT]
> Get your supported HEN running first. This project is a multi-HEN plugin plus a standalone companion app,
> not a jailbreak on its own.


## HEN compatibility

The same companion package and independent game
plugin also support nexHEN and ps4HEN; you do not need a separate build for each HEN.

| Feature | GoldHEN | nexHEN | ps4HEN |
|---|---|---|---|
| Game and streaming-app capture | Supported | Supported | Supported |
| Companion installation and plugin registration | Supported | Supported | Supported |
| Optional Shell feed | Supported | Supported | Manual payload delivery |
| BinLoader for starting Shell feed | Enable manually when prompted | Companion can enable it | Not available |
| Shell feed startup configuration in companion | Supported | Supported (automatic startup validated) | Not available |
| Native payload startup | AutoRun | Toolbox: Load at Startup (validated) | Not supported by this project |


## Tested on

The unified release has passed user-reported fresh-installation and regression tests. The firmware and hardware details below include historical results; see [release validation](../release-notes/multi-hen-v4.0.3.md#validation) for scope and remaining limitations.

| | |
|---|---|
| PS4 firmware (game plugin) | 9.00 and 12.52 |
| PS4 firmware (shell feed + standalone payload) | 9.00, 12.52, and 11.02 (reported on a PS4 Pro) |
| PS4 Pro | works in Red Dead Redemption, Devil May Cry 5, NFS Hot Pursuit Remastered, YouTube and Netflix (v4.0.2, one console). Tekken 7 stays dark and Street Fighter 6 flickers. See [Reporting a game](troubleshooting.md#reporting-a-game) |
| GoldHEN | 2.4b18.9, 2.4b18.10 and 2.4b18.12 |
| nexHEN | 1.05 and 1.10: fresh installation, game capture, manual and automatic Shell Feed startup and update notices validated |
| ps4HEN | 2.2.0 BETA: detection and game capture validated; fresh installation passed |
| LED strip | WS2812B, 229 LEDs (73 top, 41 right, 73 bottom, 42 left), starting at the bottom left and running clockwise |
| Controller | WLED, latest release |

The standalone payload supports the 39 firmware versions in the [shell-feed support list](../../shell-feed/docs/support-matrix.md). End-to-end hardware runs are recorded for 9.00, 11.02 and 12.52.

PS4 Pro support is still a work in progress. On a PS4 Pro, games that run in Pro mode load a different graphics driver (`libSceGnmDriverForNeoMode`). Since v4.0.2 the plugin hooks it automatically. This has only been tested on one Pro. If a game crashes, add this to `/data/ps4-ambilight/ps4_ambient_light.ini` and report the game:

```
[compat]
neo_driver=0
```

The [game report](troubleshooting.md#reporting-a-game) records the console model and checks which layout a game's picture fits, so a report from a Pro owner settles it; see [ps4-pro-tiling](../debugging/ps4-pro-tiling.md).

Other setups very likely work too, since the plugin uses a supported HEN and a WLED controller
on your network. If you try a different firmware, HEN version or strip, a note in an
[issue](https://github.com/mitchshimy/PS4-Ambilight/issues) helps.


## Quick start

### Before installing: choose your HEN

**GoldHEN:** Open **Settings > ★ GoldHEN ★ > Plugin Settings** and enable
**Enable Plugins Loader**. Close any running game or app first. The companion checks this switch
and prompts you if it is off.

**nexHEN:** Load nexHEN normally. The companion installs the plugin and registers it for every
title through nexHEN's plugin service. You can inspect the registration in Toolbox under
**Plugin Autoload**.

**ps4HEN:** Load ps4HEN normally. The companion installs and registers the game plugin in
ps4HEN's own plugin registry. Shell feed is available through manual payload delivery; no companion BinLoader setup is needed.

### Install and configure Ambilight

1. Complete the preparation for your HEN above.
2. Install the companion app `.pkg` from [Releases](https://github.com/mitchshimy/PS4-Ambilight/releases) like any other homebrew
   package. (To build it yourself, see [`companion-app/README.md`](../../companion-app/README.md).)
3. Open it. The app detects the active HEN; if detection is inconclusive, select the HEN manually. On **Home**, press the main button. It reads **Install**, **Update** or **Enable**,
   depending on what it finds, and puts the plugin in place:
   - **Install**: `ps4_ambient_light.prx` isn't on the console yet. Pressing it installs the bundled cross-HEN build into the detected HEN’s plugin folder.
   - **Update**: the installed `.prx` differs from the plugin bundled with this companion version.
   - **Enable**: the `.prx` is present, but its HEN-specific plugin registration is disabled or missing,
     so the active HEN is not loading it.
   - Once it's installed and enabled, the button becomes **Test Strip**.
4. Go to **Set up** and enter your WLED controller's IP address and your strip's layout. Details
   are in [Set up your strip](wled-setup.md#set-up-your-strip). **Test Strip** stays locked until this is
   done, and pressing it before then shows a reminder. **Test Strip** also stays hidden while
   anything on Home is waiting to be installed, updated or repaired.
5. Press **Test Strip**. It sends live colors from the companion app straight to your WLED
   controller, so you can check wiring, layout and color order before trusting it in a game.
6. Start a game. There is nothing else to launch: the plugin hooks the video-out path itself, and
   if `wled_host` is set and the strip is reachable, it starts streaming on its own.
7. Optional: to light the strip outside games as well, set up the
   [shell feed](installation.md#shell-feed-optional).

If something is off, [Help](../../README.md#help) is next.


## Shell feed (optional)

The plugin lights the strip while a game or streaming app is on screen. The **shell feed**,
[`shell-feed/`](../../shell-feed/README.md), is a second plugin that lights it from the PS4's own Home
screen, Settings and quick menu the rest of the time, and steps aside whenever a game starts. It is
**off by default**, available on GoldHEN, nexHEN and ps4HEN, and is confirmed working on firmware **9.00, 11.02 and 12.52** with the current standalone payload
([support matrix](../../shell-feed/docs/support-matrix.md)). With it off, the companion app does nothing
shell-related at all.

1. Open **Set up** and go to the **Shell feed** card. Turn **Shell feed** on and press **Save
   setup**.
2. If installation or repair is needed, the app redirects you to Home and returns to Set up after successful completion when you came from Set up. On **Home** a **Shell feed** banner appears next to the plugin's. Press the main button. It
   reads **Install shell feed**, or **Install all (n)** if other components are missing. It
   downloads `ps4_shell_feed.prx` into `/data/ps4-ambilight` and the Ambilight payload `ps4-ambilight.bin`
   into `/data/payloads` on GoldHEN or `/data/nexHEN/payloads` on nexHEN (folders are created if missing), and checks each file's SHA-256
   before keeping it. On ps4HEN only the Shell Feed PRX is managed; obtain the BIN separately from Releases. The app then reads **Shell feed installed**.
3. Start Shell feed using the method for your HEN:
   - **GoldHEN:** If BinLoader is disabled, the app shows an error and a native PS4 notification.
     Enable BinLoader in GoldHEN yourself, then retry.
   - **nexHEN:** Press **Enable BinLoader & Start Shell feed** if prompted. The companion can
     enable BinLoader and start the feed in one action.
   - **ps4HEN:** After completing installation, send `ps4-ambilight.bin` externally using a compatible payload sender. The companion does not send or autoload it.


The main button keeps the managed files current afterwards (only the game and Shell Feed PRXs on ps4HEN):

| Home shows | Button | Meaning |
|---|---|---|
| Shell feed not installed | **Install shell feed** | required Shell Feed files are absent |
| Shell feed needs repair | **Repair shell feed** | a required file is missing |
| Shell feed update available | **Update shell feed** | a file differs from the published build |
| any mix with the plugin | **Install all (n)** / **Update all (n)** | everything pending, plugin first |

The app prioritizes its own update check at startup and offers a native download prompt when a newer app is found. Accept it or use the Home update action to download the verified package. The app saves it to `/data/pkgs` on nexHEN or `/data/pkg` on other HENs, removes older Ambilight packages only after successful verification, and displays an update-ready notification. Install the package manually using your HEN's package installer. Offline, download the package from [Releases](https://github.com/mitchshimy/PS4-Ambilight/releases) instead.

Existing installations may show a short native maintenance dialogue on startup to organize old reports. No separate checking screen is used. See [updates and storage](../release-notes/multi-hen-v4.0.3.md).

While the Shell feed switch is on, the app claims the strip whenever Set up, Customization or Test
Strip is sending, the same way a game does, so the shell feed doesn't send over it. It lets go when
you leave those screens or press the PS button. To switch the shell feed off, turn the switch off
and press **Save setup**: it stops, and the files stay installed.

### Shell feed startup

**GoldHEN:** Enable **Autoload at boot** in Set up once the plugin is enabled and both Shell feed
files are installed. This configures GoldHEN's AutoRun list. See [loading details](../../shell-feed/docs/loading.md)
for the native Payloader and recovery instructions.

**nexHEN:** nexHEN has its own **Toolbox > Load at Startup** page and supports the entry
`ps4-ambilight.bin?autoload` in `/data/nexHEN/payloads.ini`. The companion already installs the
payload in nexHEN's payload directory. Enable **Autoload at boot** in Set up to configure this entry through nexHEN's native daemon. Enabling also attempts to start the payload immediately; disabling only changes startup behaviour.
Automatic Shell feed startup through nexHEN has been confirmed working on the console.

**ps4HEN:** Automatic startup is unavailable; send the payload manually after each reboot when needed.

To try the install flow without publishing a release, serve the files from your PC with
[`tools/serve_local_release.py`](../../tools/serve_local_release.py), see
[local-install-testing](../development/local-install-testing.md).

