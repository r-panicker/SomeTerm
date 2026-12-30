<div align="center">

<img src="docs/icon.svg" alt="" width="88">

# SomeTerm

**A serial terminal with live plotting for teaching labs and embedded development.**
In the tradition of RealTerm and Tera Term, with an Arduino-style plotter built in, and TCP and Telnet to reach and bridge devices.
Runs in Chrome or Edge with nothing to install, or as a desktop app on Windows, macOS (Apple Silicon) and Linux.

[![Build and release](https://github.com/r-panicker/SomeTerm/actions/workflows/release.yml/badge.svg)](https://github.com/r-panicker/SomeTerm/actions/workflows/release.yml)
[![Latest release](https://img.shields.io/github/v/release/r-panicker/SomeTerm?include_prereleases&sort=semver)](https://github.com/r-panicker/SomeTerm/releases)

**[Open in the browser](https://r-panicker.github.io/SomeTerm/)** · [Download the desktop app](https://github.com/r-panicker/SomeTerm/releases/latest) · [User guide](docs/user-guide.md) · [Design and RealTerm parity](docs/specs.md)

<img src="docs/images/split-dark.png" alt="SomeTerm in Split view: timestamped terminal with colour-coded log lines next to a live plot of three series" width="900">

</div>

## Features

### Connect

| | |
|---|---|
| Port settings | Preset and custom baud rates, 5–8 data bits, none/even/odd/mark/space parity, 1/1.5/2 stop bits, RTS/CTS and XON/XOFF flow control |
| Line control | DTR and RTS toggles, timed break, live CTS/DSR/DCD/RI indicators |
| Throughput | Designed for sustained streams at 921600 baud and higher |
| Auto-reconnect | Unplug or reset the board and the connection picks it up again with the same settings, even under a new port name |
| Several connections | Serial ports and network connections side by side, a merged **Monitor** of all traffic, and forwarding or bridging between them |
| Profiles | Save a connection's settings, including a TCP/Telnet host and port; matched by USB ID (and serial number on desktop) and applied automatically |
| Network | Raw TCP and Telnet, as client or server (desktop app) |
| Bridging | Forward one connection's data out of another, or bridge both ways: serial ⇄ serial, serial ⇄ TCP/Telnet, TCP ⇄ TCP. Serial bridging works in the browser too |

### See the data

| | |
|---|---|
| Views | ASCII, Hex, Dec (each byte 0–255), Bin, and **Int/Float**: decode the stream as int8–int32 or float32/64, either byte order, with alignment. Binary packets can each start a row, split on a pause or on sync bytes |
| Terminal | Timestamps, ANSI colours, RealTerm-style `[CR]` `[LF]` control-character display, sent data inline |
| Find | Live search with regex, case matching and a filter mode |
| Colour rules | Keep errors red and OK/PASS green across every connection; one click turns a search into a rule |
| Direct typing | Type in ASCII Terminal mode and keys go straight to the device, with optional coloured local echo |
| xterm | Terminal emulator view (VT100/xterm) for boot menus, `top` and editors, with Tera Term-style new line on CR |

### Plot

| | |
|---|---|
| Arduino-style | Any line of numbers is plotted: `1,2,3`, `1 2 3`, `temp:23.1,hum:41`, `temp=23.1 hum=41` |
| Analyse | Zoom, pause, A/B cursors with Δt and frequency, min/max/mean/σ over the visible range |
| Modes | Against time, **XY** (Lissajous figures, I–V curves), and **spectrum** (FFT in dB with peak readout) |
| Conversions | Per-series expression and unit, e.g. `x*3.3/4095` in V; PNG export for reports, CSV with units |

<img src="docs/images/spectrum-light.png" alt="Spectrum view in the light theme with the peak frequency of each series in the toolbar" width="900">

### Send

| | |
|---|---|
| Input | Text with `\r \n \t \xNN` escapes, or bytes as numbers (`65 0x41 $41 41h 0b1000001 'A'`); history with ↑/↓ |
| Quick sends | Buttons for the commands you send most, Alt+1…9 |
| Send lines | RealTerm-style lines with **Send ASCII**, **Send Numbers** and independent +CR/+LF endings |
| Framing | Line ending plus Sum8, XOR8, CRC-8, CRC-16 (Modbus, CCITT) or CRC-32 |
| Timing | Repeat N times or forever; inter-byte and inter-line delays also pace pasted text for slow consoles |
| File upload | Raw, XMODEM, XMODEM-1K or YMODEM, for bootloaders and U-Boot |
| Half duplex | Wait for each character's echo, or hold RTS while transmitting for RS-485 adapters |
| Auto-replies | Answer prompts automatically: text or regex patterns with `$1` substitution and a loop guard |

### Logging and replay

| | |
|---|---|
| Logging | Timestamped text, raw bytes or timestamped hex; received, sent or both; straight to disk or in memory |
| Triggers and limits | Start after N bytes or on a piece of text, stop after a size or time |
| Rotation | Split into numbered files every N MB or N minutes for long unattended logs |
| Record and replay | Save a session as `.strec` and play it back later, at speed or instantly, with seeking. Handy for marking and demos with no hardware |

### Settings in tabs, RealTerm style

Settings stay below the terminal and plot in Send, Display, Plot, Automation, Logging, Port, Profiles and App tabs. Unsupported options are disabled with an explanation. **Hide** folds the panel away; the status bar still shows the active profile, serial framing and any bridge. Light, dark and system themes are available, with keyboard shortcuts for common actions.

<img src="docs/images/settings-light.png" alt="The Send tab under the terminal and plot, with send lines, line ending, timing and file" width="900">

## Get it

### Desktop app

Download the installer for your OS from [Releases](https://github.com/r-panicker/SomeTerm/releases/latest). The desktop builds are not code-signed, so Windows and macOS may require these first-launch steps.

#### Windows

1. Right-click the downloaded installer and open **Properties → General**.
2. In the **Security** section at the bottom, check **Unblock**, then click **Apply → OK**. If Unblock is not shown, skip this step.
3. Run the installer. If SmartScreen appears, choose **More info → Run anyway**.

Antivirus software may also flag unsigned or less widely downloaded executables. The source code is public, and [build instructions](#build-from-source) are available for review.

#### macOS (Apple Silicon)

Open the `.dmg` and drag **SomeTerm** into **Applications**. Then open Terminal and run:

```bash
xattr -dr com.apple.quarantine "/Applications/SomeTerm.app"
open "/Applications/SomeTerm.app"
```

This removes the download quarantine flag from SomeTerm. If `xattr` reports a permission error, rerun that command with `sudo`.

#### Linux (x64)

On **Ubuntu 24.04 or later**, install the `.deb` from your download folder; `apt` also installs its dependencies:

```bash
sudo apt install ./SomeTerm_*_amd64.deb
```

For the portable AppImage, make it executable and launch it:

```bash
chmod +x ./SomeTerm_*.AppImage
./SomeTerm_*.AppImage
```

### Browser

Open **https://r-panicker.github.io/SomeTerm/** in Chrome or Edge. No installation is needed.

It always runs the latest code on `main`. Visits to this page are counted with [GoatCounter](https://www.goatcounter.com/), which uses no cookies and collects no personal data; the desktop app and copies you host yourself send nothing. To run a copy yourself, unzip `SomeTerm-web-<version>.zip` from a release, start a local server in that folder, and open http://localhost:8000:

```bash
python -m http.server 8000
```

Web Serial needs HTTPS or `localhost`, so opening `index.html` straight from disk won't work.

### Arduino examples

Open [SomeTermTester.ino](examples/SomeTermTester/SomeTermTester.ino) in the Arduino IDE and upload it to your board. Connect at **115200, 8N1**, with **Local echo** off, then enter `help` for the test menu or `all` for the visual suite. Use **xterm** for cursor, erase and screen-editing tests.

[Tilt Labyrinth](examples/Arduino101TiltLabyrinth/Arduino101TiltLabyrinth.ino) is a tilt-controlled ANSI maze for the **Arduino 101**, using **CurieIMU**. Connect at **115200, 8N1** in **xterm**, keep the board still during calibration, then tilt to move. **R** restarts, **C** recalibrates and **P** pauses or resumes.

[STM32 Tilt Labyrinth](examples/STM32TiltLabyrinth/STM32TiltLabyrinth.ino) uses the **B-L475E-IOT01A** and its onboard **LSM6DSL**, with no external wiring or extra libraries. Upload with the **STM32 MCU based boards** core and connect to the **ST-LINK Virtual COM port** at **115200, 8N1** in **xterm**. Hold the board still during calibration, then tilt to move. **R** restarts, **C** or the blue user button recalibrates and restarts, and **P** pauses or resumes. See the [Arduino examples in the user guide](docs/user-guide.md#arduino-examples) for board and upload settings.

### Browser or desktop?

Both use the same interface and features wherever the platform supports them:

| | Browser (Web Serial) | Desktop |
|---|---|---|
| 5/6 data bits, XON/XOFF | no | yes |
| Mark/space parity, 1.5 stop bits | no | Windows |
| Port names | USB vendor and ID only; ports without one, and identical adapters, are numbered (`Serial port #1`) | the system's own (`COM3`, `/dev/ttyUSB0`) |
| Ports the OS doesn't list (socat, ptys) | no | yes, with **Enter path…** |
| RI input | yes | no |
| TCP and Telnet | no | yes |

## Build from source

Needs Node 24 and pnpm 10.28.0. Desktop development also needs the pinned Rust toolchain in `rust-toolchain.toml` and [Tauri prerequisites](https://v2.tauri.app/start/prerequisites/). On Debian/Ubuntu, install `libwebkit2gtk-4.1-dev libudev-dev libayatana-appindicator3-dev librsvg2-dev patchelf`.

```bash
pnpm install
```

Useful commands:

```bash
pnpm dev            # browser: open the printed URL in Chrome or Edge
pnpm dev:desktop    # desktop app
pnpm typecheck      # TypeScript and Svelte checks
pnpm test           # TypeScript tests, no hardware needed
pnpm test:native    # Rust serial PTY, TCP and Telnet tests
```

`pnpm build:desktop` builds the desktop executable. `pnpm dist:desktop` builds an installer for the OS you're on. Pushing a `v*` tag, or running the **Build and release** workflow with a tag filled in, builds all of them on GitHub Actions and publishes a release.

## Project layout

```
packages/
  core/                 transport interface, parsing, plotting maths, capture, send logic (pure TypeScript)
  transport-webserial/  Web Serial driver
  transport-tauri/      desktop command/channel adapter for the shared UI
  transport-native/     Rust serial, TCP and Telnet backend
apps/
  web/                  Svelte 5 + Vite user interface
  tauri/                Rust desktop shell and packaging
examples/
  SomeTermTester/       Arduino terminal and streaming test sketch
  Arduino101TiltLabyrinth/  Arduino 101 tilt-controlled ANSI maze (CurieIMU)
  STM32TiltLabyrinth/    STM32 tilt-controlled ANSI maze (LSM6DSL)
```

The browser and desktop use the same Svelte app, settings, plotting, automation, capture and replay code. Differences come from transport or platform capabilities: Web Serial instead of OS serial access, no browser TCP/Telnet, and browser file-picker support instead of native dialogs.

All I/O, serial and network alike, goes through one `SerialTransport` interface, so the core never knows which driver is underneath. A loopback and a replay transport make every feature testable without hardware.

## Scope

SomeTerm is about low-level serial communication, made for teaching labs and students: seeing exactly what goes over the wire, plotting it, and talking to boards and bootloaders. TCP and Telnet are there to reach and bridge serial devices, not as a general network toolkit. For other jobs, these are excellent:

| For | Try |
|---|---|
| SSH and SFTP in one window, in the mould of MobaXterm and WinSCP | [Tabby](https://tabby.sh/) or [Submarine](https://github.com/sinaxhpm/submarine) |
| Sending and receiving TCP, UDP, SSL and HTTP for network testing | [Packet Sender](https://packetsender.com/) |

Usable and actively developed. Serial parity with RealTerm is close: see the [parity checklist](docs/specs.md#realterm-parity-checklist) for what's done. Not planned for now: protocol decoders (Modbus, SLIP, COBS), I2C and other non-serial RealTerm features, and mobile.

## Credits

Created by **Rajesh Panicker**.

Inspired by [RealTerm](https://realterm.sourceforge.io/), [Tera Term](https://teratermproject.github.io/), GTKTerm and the Arduino Serial Plotter. SomeTerm is an independent implementation written from scratch; it is not affiliated with those projects and shares no code with them.

The xterm view uses [xterm.js](https://xtermjs.org/), and plotting uses [uPlot](https://github.com/leeoniya/uPlot).
