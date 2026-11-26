# Thrustmaster Wheel Settings

Configure a **T150, TMX, T300RS, or T248** from KDE Plasma on Linux. The
app ships 86 game presets for each model, plus manual controls and saved
profiles. It has light and dark themes and can stay in the system tray.

<a href="docs/screenshots/wheel-settings-light.png"><img src="docs/screenshots/wheel-settings-light.png" width="49%" alt="T300RS wheel controls for Assetto Corsa in the light theme"></a>
<a href="docs/screenshots/game-settings-dark.png"><img src="docs/screenshots/game-settings-dark.png" width="49%" alt="T248 on-wheel and in-game settings for Assetto Corsa in the dark theme"></a>

This fork also maintains the Linux `hid-t150` and FreeBSD `ht150`
drivers for the T150 and TMX. It adds driver presets, Oversteer-compatible
settings, and Fedora DKMS packaging. [Original project](https://github.com/scarburato/t150_driver)

## Supported wheels

| Wheel | Linux driver | Rotation | Setup |
| --- | --- | --- | --- |
| T150 / T150RS | `hid-t150` | 270°–1080° | Select PS3 mode before connecting |
| TMX | `hid-t150` | 270°–900° | Initialize the wheel on Linux before binding the driver |
| T300RS | `hid-tmff2` | 40°–1080° | Install the external driver and its settings permissions |
| T248 | `hid-tmff2` | 140°–900° | Install the external driver and its settings permissions |

## Quick start on Linux

1. Install the driver for your wheel. For the T150 and TMX, run
   `sudo ./install.sh` from the repository root with matching kernel
   headers installed. For the T300RS and T248, follow the external
   driver and udev setup. [T150 and TMX driver guide](docs/linux-driver.md) ·
   [T300RS and T248 setup](docs/wheel-settings.md#t300rs-and-t248-driver-setup)
2. Build and install the desktop app with CMake, a C++ compiler, and Qt
   Widgets and D-Bus development packages. The default build selects Qt
   6 or Qt 5 when available. Qt 4.8 is supported for KDE 4.

   ```sh
   mkdir -p build/t150-control
   (
       cd build/t150-control
       cmake ../../app -DCMAKE_INSTALL_PREFIX="$HOME/.local"
       cmake --build .
       cmake --build . --target install
   )
   ```

3. Open **Thrustmaster Wheel Settings** from the application menu. Select
   the connected wheel and choose a game. Click **Apply to wheel** to send
   the driver settings. Double-click a preset to apply it directly.

KDE 4 builds use `-DT150_QT_MAJOR=4` at configure time. The app can also
start in the tray at login. [Desktop setup and autostart](docs/wheel-settings.md)

## Game presets

The app applies steering rotation, global gain, spring and damper
scaling. The T150 and TMX also expose hardware centering. The
**In-game settings** tab shows the values to enter in the game and the
T248’s on-wheel menu values where applicable. For guides with per-car
rotation, choose whether to keep the current angle or enter a new one.

Each preset links to
its original guide for calibration and game-specific setup.
[Guide index](https://www.briankoponen.com/simracing.html) ·
[Catalog and settings reference](docs/wheel-settings.md#game-preset-catalogs)

## Verification

The T150RS was tested on hardware with firmware 35. The desktop app
builds with Qt 4.8, Qt 5 and Qt 6. The Plasma launcher and tray were
verified on Wayland, and the Qt 4.8 tray was tested on X11. App detection
and settings writes for all four models are covered by simulated sysfs
tests. Physical T300RS and T248 validation is pending.

Run the test suite from the app build directory and the encoder check
from the repository root.

```sh
(cd build/t150-control && ctest --output-on-failure)
make test-encode
```

## Documentation

| Guide | Contents |
| --- | --- |
| [Desktop app and presets](docs/wheel-settings.md) | Qt builds, tray autostart, T300RS/T248 driver permissions, profiles and catalogs |
| [Linux T150 and TMX driver](docs/linux-driver.md) | Initialization, DKMS, sysfs, Fedora packaging and troubleshooting |
| [FreeBSD T150 and TMX driver](docs/freebsd.md) | `ht150.ko`, `ht150ctl`, sysctl settings and force-feedback limits |

## License

The desktop application uses [GPL-3.0-only](app/COPYING). The T150/TMX
driver and its support files use [GPL-2.0](LICENSE).
