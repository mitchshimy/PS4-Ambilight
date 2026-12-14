<div align="center">
  <img src="companion-app/sce_sys/icon0.png" alt="PS4 Ambilight" width="420">

  <h1>PS4 Ambilight</h1>
  <p><strong>Real-time ambient lighting, directly from your PS4.</strong></p>

  <a href="https://github.com/mitchshimy/PS4-Ambilight/releases"><img alt="GitHub release" src="https://img.shields.io/github/v/release/mitchshimy/PS4-Ambilight?label=release&style=flat-square"></a>
  <a href="https://github.com/mitchshimy/PS4-Ambilight/actions"><img alt="GitHub Actions" src="https://img.shields.io/badge/build-GitHub%20Actions-2088FF?style=flat-square&logo=githubactions&logoColor=white"></a>
  <a href="LICENSE"><img alt="GPL-3.0 license" src="https://img.shields.io/badge/license-GPL--3.0-blue?style=flat-square"></a>
  <a href="https://kno.wled.ge/"><img alt="WLED" src="https://img.shields.io/badge/compatible%20with-WLED-6554C0?style=flat-square"></a>

  <p><a href="https://github.com/mitchshimy/PS4-Ambilight/releases"><strong>Download</strong></a> · <a href="#quick-start">Quick start</a> · <a href="#compatibility">Compatibility</a> · <a href="#help">Help</a> · <a href="#documentation">Documentation</a></p>
</div>

---

PS4 Ambilight reads your console's video output and streams the colors along the edges of your screen to a [WLED](https://kno.wled.ge/) LED strip over your network. It works in games, Netflix and YouTube, with optional lighting for the PS4 interface itself.

**No capture card. No external PC. No extra device between your PS4 and TV.**

## Features

- Real-time edge lighting in games and supported streaming apps, with SDR and HDR detection.
- Automatic letterbox detection, separate Game and Movie presets, and adjustable color and smoothing.
- Optional **Shell Feed** for the Home screen, Settings and quick menu.
- On-console companion app for installation, configuration, live strip testing and verified updates.
- One companion package and game plugin for GoldHEN, nexHEN and ps4HEN.

## Quick start

For detailed HEN preparation, installation and updates, see the [installation guide](docs/guides/installation.md).

### What you need

A PS4 running a supported HEN, a WLED controller and an LED strip on the same network as the console. This project is not a jailbreak.

### Installation

1. Load your HEN. On **GoldHEN**, close running apps and enable **Settings > ★ GoldHEN ★ > Plugin Settings > Enable Plugins Loader**. On nexHEN and ps4HEN, the companion handles plugin registration.
2. Download and install `ps4-ambilight-app.pkg` from [Releases](https://github.com/mitchshimy/PS4-Ambilight/releases).
3. Open the companion app, confirm your HEN if prompted, and follow the main action on **Home** to install or enable the plugin.
4. In **Set up**, enter your WLED controller's IPv4 address (DDP port **4048** by default), LED counts for each edge, start corner, direction and color order. Save your setup.
5. Return to Home and select **Test Strip**. Once the colors and layout look right, launch a game. Ambilight starts automatically.

## Companion app

<table>
  <tr>
    <td width="50%" align="center"><img src="companion-app/assets/screenshots/home.jpg" alt="Home screen" width="100%"><br><strong>Home</strong><br>Install, update and test</td>
    <td width="50%" align="center"><img src="companion-app/assets/screenshots/setup.jpg" alt="Set up screen" width="100%"><br><strong>Set up</strong><br>Network and LED layout</td>
  </tr>
  <tr>
    <td align="center"><img src="companion-app/assets/screenshots/customization.jpg" alt="Customization screen" width="100%"><br><strong>Customization</strong><br>Fine-tune colors and motion</td>
    <td align="center"><img src="companion-app/assets/screenshots/help.jpg" alt="Help screen" width="100%"><br><strong>Help</strong><br>Troubleshooting on console</td>
  </tr>
</table>

## Compatibility

<a name="tested-on"></a>

| HEN | Tested versions | Game capture | Shell Feed | Shell Feed autoload |
| --- | --- | --- | --- | --- |
| GoldHEN | 2.4b18.9, 2.4b18.10, 2.4b18.12 | Supported | Supported | AutoRun |
| nexHEN | 1.05, 1.10 | Supported | Supported | Load at Startup |
| ps4HEN | 2.2.0 BETA | Supported | Manual payload | Not available |

Game plugin tested on firmware **9.00 and 12.52**. Shell Feed and its standalone payload have hardware results on **9.00, 11.02 and 12.52**. The payload's [firmware support list](shell-feed/docs/support-matrix.md) covers 39 versions; not all have been tested end to end.

> [!NOTE]
> PS4 Pro support is still a work in progress. Historical v4.0.2 testing on one Pro confirmed several games and media apps, but Tekken 7 stayed dark and Street Fighter 6 flickered. See [release validation](docs/release-notes/multi-hen-v4.0.3.md#validation) and [title compatibility](docs/debugging/title-compatibility.md).

## Shell Feed (optional)

Want ambient lighting outside games too? Enable **Shell feed** in **Set up**, save, and follow the installation or repair action on Home.

| HEN | How to start |
| --- | --- |
| GoldHEN | Enable BinLoader manually when prompted, then start from Home. |
| nexHEN | Use the Home action to enable BinLoader and start the feed if needed. |
| ps4HEN | Send `ps4-ambilight.bin` externally using a compatible payload sender. |

GoldHEN and nexHEN also support **Autoload at boot** in the companion app. Shell Feed is off by default. See the [Shell Feed guide](shell-feed/README.md) and [loading instructions](shell-feed/docs/loading.md).

## Help

Scanning the companion app Help QR code? You are in the right place. See the table below or the [full troubleshooting guide](docs/guides/troubleshooting.md).

| Problem | First thing to try |
| --- | --- |
| Strip stays dark | Check the WLED IP, UDP port 4048 and network connectivity; use Test Strip. |
| Colors are scrambled | Check start corner, direction and color order one at a time. |
| Test Strip is missing | Complete pending installation, update, repair or enable actions on Home. |
| Plugin does not load | Check GoldHEN's loader switch or the active HEN's plugin registration. |
| Update fails | Retry from Home or obtain matching files from Releases. Companion PKG updates must be installed manually. |
| A title crashes, flickers or stays dark | Update to the latest applicable release and submit a game report. |

For more help, see the [companion app guide](companion-app/README.md), [release guide](docs/release-notes/multi-hen-v4.0.3.md) and [documentation index](docs/README.md).

### Reporting a game

See the [complete reporting instructions](docs/guides/troubleshooting.md#reporting-a-game).

Enable diagnostic reports in `/data/ps4-ambilight/ps4_ambient_light.ini` (reuse the existing `[compat]` section if present):

```ini
[compat]
report_file=1
```

Play the affected title for a minute, then retrieve `/data/ps4-ambilight/reports/ps4_ambient_report_<TITLEID>.txt` via FTP and attach it to a [game report](https://github.com/mitchshimy/PS4-Ambilight/issues/new?template=title-report.yml). If no report is created, mention that too. Reports are off by default. See [report file details](docs/debugging/report-file.md).

## Documentation

<a name="set-up-your-strip"></a>
<a name="configuration"></a>
<a name="how-it-works"></a>
<a name="building-the-plugin"></a>

| User guide | Contents |
| --- | --- |
| [Installation](docs/guides/installation.md) | HEN setup, tested hardware, updates and Shell Feed |
| [WLED setup](docs/guides/wled-setup.md) | Network and LED strip layout |
| [Configuration](docs/guides/configuration.md) | Settings, presets and controls |
| [Troubleshooting](docs/guides/troubleshooting.md) | Detailed fixes and game reports |
| [Technical reference](docs/development/readme-technical-reference.md) | Capture internals, builds and repository layout |


| Guide | Contents |
| --- | --- |
| [Companion app](companion-app/README.md) | App usage, settings and building |
| [Default configuration](plugin/config/ps4_ambient_light.ini) | INI settings and defaults |
| [Storage layout](docs/development/storage-layout.md) | HEN-specific paths, configuration and reports |
| [Shell Feed](shell-feed/README.md) | System-interface lighting and loading |
| [Architecture](docs/architecture.md) | Capture, processing and network output |
| [Title compatibility](docs/debugging/title-compatibility.md) | Known game-specific behavior |
| [Development & CI](docs/development/ci-and-releases.md) | Toolchain, builds and releases |
| [Release guide](docs/release-notes/multi-hen-v4.0.3.md) | Multi-HEN changes, validation and limitations |
| [All documentation](docs/README.md) · [Changelog](CHANGELOG.md) | Technical research and release history |

<details>
<summary><strong>Building from source</strong></summary>

Requires OpenOrbis PS4 Toolchain (`OO_PS4_TOOLCHAIN`), clang, lld, make and Python 3. No GoldHEN SDK is required.

```sh
make
make -C shell-feed
python3 tools/sync_bundled_plugin.py build/game/ps4_ambient_light.prx
```

See the [companion build guide](companion-app/README.md) and [CI documentation](docs/development/ci-and-releases.md) for the remaining steps.

</details>

<a name="support-the-project"></a>

## Community & support

PS4 Ambilight is free and open source. Star the repository, [report a bug or suggest a feature](https://github.com/mitchshimy/PS4-Ambilight/issues), or contribute a pull request.

**Community extension:** [ps4-ambilight-ir-bridge](https://github.com/ahmadanka1/ps4-ambilight-ir-bridge) — an independent ESP32 proof of concept for non-addressable RGB strips via IR. It produces single-color mood lighting rather than per-edge Ambilight and is not maintained or tested by this project.

<div align="center">
  <a href="https://ko-fi.com/mitchshimy"><img alt="Support on Ko-fi" src="https://img.shields.io/badge/Support%20on-Ko--fi-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white"></a>
</div>

## Credits & license

Originally developed with [GoldHEN](https://github.com/GoldHEN/GoldHEN) and its [plugin SDK](https://github.com/GoldHEN/GoldHEN_SDK). The independent implementation uses OpenOrbis and the [MinHook HDE64 decoder](third_party/minhook-hde64/README.md). The companion's Help QR code uses [Project Nayuki's QR Code generator](https://github.com/nayuki/QR-Code-generator).

Licensed under [GNU GPL v3](LICENSE).
