# Thrustmaster Wheel Control

**Force feedback and game presets for Thrustmaster racing wheels on Linux.**

Set up your **T150, T150RS, TMX, T300RS, or T248** for sim racing on KDE
Plasma. Pick a game, apply the wheel settings, then dial in steering
rotation and force feedback (FFB) to your liking. Save your setup as a
profile you can reuse the next time you race.

[Download the latest release](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/releases/latest) ·
[Check wheel compatibility](#supported-wheels) ·
[Install on Linux](#quick-start-on-linux) ·
[Explore game presets](#game-presets)

<a href="docs/screenshots/wheel-settings-light.png"><img src="docs/screenshots/wheel-settings-light.png" width="49%" alt="Light theme showing T300RS steering rotation and force feedback controls for Assetto Corsa"></a>
<a href="docs/screenshots/game-settings-dark.png"><img src="docs/screenshots/game-settings-dark.png" width="49%" alt="Dark theme showing T248 on-wheel values and Assetto Corsa settings in the In-game settings tab"></a>

## What you can do

- **Set up a game quickly.** Search 86 titles for each supported wheel.
  The preset catalog is bundled with the app, so you can browse it
  offline and preview settings before connecting the wheel.
- **Fine-tune the wheel.** Set steering rotation, overall FFB gain,
  and spring and damper strength. The T150 and TMX also let you
  adjust the wheel’s own centering force. Use **Read wheel** to see
  the driver’s current values before making changes.
- **Keep your preferred setups.** Save a profile with your own settings
  so you can switch back to a familiar setup after trying another game
  or car.
- **Keep controls close on Plasma.** Open the app from the application
  menu or the steering-wheel system tray icon. Choose a light or dark
  theme and optionally start the app in the tray at login.

## Supported wheels

| Thrustmaster wheel | Linux driver | Steering rotation | What to do before first use |
| --- | --- | --- | --- |
| T150 / T150RS | Bundled `hid-t150` | 270°–1080° | Select PS3 mode before connecting |
| TMX | Bundled `hid-t150` | 270°–900° | [Run the TMX initializer](docs/linux-driver.md#initialize-a-tmx-on-linux) |
| T300RS | Bundled `hid-tmff2` | 40°–1080° | [Install with `--hid-tmff2`](docs/wheel-settings.md#t300rs-and-t248-driver-setup) |
| T248 | Bundled `hid-tmff2` | 140°–900° | [Install with `--hid-tmff2`](docs/wheel-settings.md#t300rs-and-t248-driver-setup) |

The table shows the rotation ranges exposed by the supported Linux
drivers. The desktop app builds with Qt 6, Qt 5, and Qt 4.8 for KDE 4.
FreeBSD has a T150/TMX kernel module and the `ht150ctl` command-line utility.
[FreeBSD installation guide](docs/freebsd.md#install)

## Download

Download the `thrustmaster-wheel-control-*.tar.gz` asset and its
`SHA256SUMS` file from GitHub Releases. Extract the archive and run the
installation commands from that directory. The source tree includes the app,
game presets, T150/TMX drivers for Linux and FreeBSD, and the Linux
`hid-tmff2` driver and initializer for the T300RS and T248.
[Latest release](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/releases/latest) ·
[Development source](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/archive/refs/heads/master.tar.gz)

The install guide includes package commands for CachyOS, Arch Linux,
Fedora, Debian and Ubuntu, plus instructions for obtaining matching
FreeBSD kernel sources. The Linux installer builds the bundled drivers
using matching kernel headers. DKMS can rebuild them on kernel updates.
[Downloads and dependencies](docs/install.md) ·
[T300RS and T248 driver setup](docs/wheel-settings.md#t300rs-and-t248-driver-setup)

## Quick start on Linux

1. **Install your wheel driver.** For the T150 and TMX, run
   `sudo ./install.sh` from the extracted directory with matching kernel
   headers installed. For the T300RS and T248, run
   `sudo ./install.sh --hid-tmff2`. [T150 and TMX installation](docs/linux-driver.md#install-the-driver) ·
   [T300RS and T248 installation](docs/wheel-settings.md#t300rs-and-t248-driver-setup)
2. **Build the desktop app.** Install CMake, a C++ compiler and the Qt
   development packages for your distribution, then install the app
   for your account. [Desktop app dependencies](docs/install.md#linux-desktop-app)

   ```sh
   mkdir -p build/t150-control
   (
       cd build/t150-control
       cmake ../../app -DCMAKE_INSTALL_PREFIX="$HOME/.local"
       cmake --build .
       cmake --build . --target install
   )
   ```

3. **Apply your first preset.** Open **Thrustmaster Wheel Control**
   from the application menu, select the connected wheel, and choose
   your game. Click **Apply to wheel** or double-click the preset.
   Use the **In-game settings** tab to finish setup in the game.

For KDE 4, add `-DT150_QT_MAJOR=4` to the CMake configure command.
[Desktop setup and tray autostart](docs/wheel-settings.md#build-and-desktop-integration)

## Game presets

The catalogs cover circuit racing, rally, and driving simulators,
including **Assetto Corsa**, **Assetto Corsa Competizione**,
**Automobilista 2**, **Le Mans Ultimate**, **DiRT Rally 2.0**,
**EA Sports WRC**, **BeamNG.drive**, and **Euro Truck Simulator 2**.
Each title has wheel-specific values and a link to its original
calibration guide by Brian Koponen.
[Brian Koponen’s sim racing guides](https://www.briankoponen.com/simracing.html) ·
[Browse the full preset catalogs](docs/wheel-settings.md#game-preset-catalogs)

| Game | Wheel | Example preset values |
| --- | --- | --- |
| Assetto Corsa | T300RS | 1080° steering rotation and 75% overall FFB gain |
| GRID 2 | T300RS | 180° steering rotation and 75% overall FFB gain |
| Assetto Corsa Competizione | T248 | 65% overall FFB gain, with the current rotation kept by default and individual GT3 and GT4 angles listed |

**Apply to wheel** sends the wheel settings to the driver. Enter the
values from **In-game settings** in the game’s menus. T248 presets also
show the wheel’s physical **ROT**, **FORCE**, and **FFB** menu values
where the guide provides them. When a guide specifies different steering
angles by car, you can keep the current rotation or enter the angle
for the car you’re driving.

## Linux and FreeBSD T150/TMX drivers

The bundled Linux `hid-t150` driver supports wheel input and Linux
force-feedback effects such as constant force, spring, damper, and
periodic effects. Its settings are also compatible with Oversteer.
Use `t150-preset` to switch wheel feel from the command line, or
build the Fedora DKMS RPM to manage kernel rebuilds. [Linux driver guide](docs/linux-driver.md)

The FreeBSD `ht150.ko` driver provides wheel inputs, adjustable settings
and a force-feedback test through `ht150ctl`. In-game force feedback
through evdev is unavailable on stock FreeBSD.
[FreeBSD driver guide](docs/freebsd.md)

## Troubleshooting and feedback

- **The wheel shows as Offline.** Confirm the wheel has initialized and
  check which driver owns the device. For `hid-tmff2`, reconnect the wheel
  after installing the permissions rule.
  [T150/TMX detection](docs/linux-driver.md#confirm-the-driver-owns-the-wheel) ·
  [T300RS/T248 detection and permissions](docs/wheel-settings.md#t300rs-and-t248-driver-setup)
- **A T150 or TMX steers, but has no force feedback.** Check whether
  Linux bound the wheel to `hid-generic` and follow the rebind steps.
  [Linux driver troubleshooting](docs/linux-driver.md#troubleshooting)

If you run into a setup problem, share your wheel model, Linux
distribution or FreeBSD release, kernel version, and the game if
relevant. To suggest a preset update, include a link to the settings guide.
[Report a problem or suggest a preset](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/issues)

## Verification

- **Hardware.** The T150RS was tested with firmware 35. Physical TMX,
  T300RS, and T248 validation is pending.
- **Desktop app.** Builds and tests passed with Qt 4.8, Qt 5, and Qt 6.
  The Plasma launcher and tray were verified on Wayland, and the Qt 4.8
  tray was tested on X11. Simulated sysfs tests cover detection and
  settings writes for all four models.
- **FreeBSD.** The FreeBSD 14.4 VM test verified the driver build, load,
  and uninstall, along with installation of `ht150ctl` and the devd
  rule. Physical FreeBSD wheel testing is pending.

Run the test suite from the app build directory and the encoder check
from the repository root.

```sh
(cd build/t150-control && ctest --output-on-failure)
make test-encode
```

## Documentation

| Guide | Contents |
| --- | --- |
| [Downloads and dependencies](docs/install.md) | Source download, package commands, and installation paths for Linux and FreeBSD |
| [Desktop app and presets](docs/wheel-settings.md) | Qt builds, tray autostart, T300RS/T248 driver permissions, profiles and catalogs |
| [Linux T150 and TMX driver](docs/linux-driver.md) | Initialization, DKMS, sysfs, Fedora packaging and troubleshooting |
| [FreeBSD T150 and TMX driver](docs/freebsd.md) | `ht150.ko`, `ht150ctl`, sysctl settings and force-feedback limits |

## License

The desktop application uses [GPL-3.0-only](app/COPYING). The T150/TMX
driver and its support files use [GPL-2.0](LICENSE).

The bundled `hid-tmff2` and `hid-tminit` source retains its upstream
license files and copyright notices. [Upstream revisions and licenses](third-party/UPSTREAM.md)

The T150/TMX driver started with scarburato’s Linux driver project.
[Original t150_driver repository](https://github.com/scarburato/t150_driver)
