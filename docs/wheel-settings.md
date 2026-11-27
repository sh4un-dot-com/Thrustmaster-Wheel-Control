# Thrustmaster Wheel Control on Linux

The desktop app uses the running wheel driver’s sysfs controls. The
T150 and TMX use this repository’s `hid-t150`. The T300RS and T248 use
the external `hid-tmff2` project. [Supported wheels and quick start](../README.md)

## T300RS and T248 driver setup

Install `hid-tmff2`, including the wheel initializer described by its
maintainer. Its force-feedback module is named `hid-tmff-new`. Use the
kernel headers and compiler for your running kernel.
[Upstream installation guide](https://github.com/Kimplul/hid-tmff2#installation)

On CachyOS and Arch, install `hid-tmff2-dkms-git` with an AUR helper
such as `paru -S hid-tmff2-dkms-git`. Install the headers for each kernel
you use, such as `linux-cachyos-headers` for the standard CachyOS kernel.
DKMS rebuilds the module on kernel updates when matching headers are
installed.
[AUR package](https://aur.archlinux.org/packages/hid-tmff2-dkms-git)

For a source installation, unplug the wheel and install Git, DKMS and
the [kernel build dependencies](linux-driver.md#dependencies). Clone
with submodules to download the wheel initializer along with the driver.
Run these commands from a directory where you can keep the upstream checkout.

```sh
git clone --recurse-submodules https://github.com/Kimplul/hid-tmff2.git
(cd hid-tmff2 && sudo ./dkms/dkms-install.sh)
```

The upstream guide also covers a manual build for the running kernel.
On a Clang-built kernel such as standard CachyOS, use `make LLVM=1`
and `sudo make LLVM=1 install` with the matching LLVM toolchain.
Repeat the manual install when you update the kernel.

From the extracted Thrustmaster Wheel Control directory, install the
settings permissions rule, then reconnect the wheel so udev applies it.

```sh
sudo install -Dm644 app/99-t150-control-tmff2.rules /etc/udev/rules.d/99-t150-control-tmff2.rules
sudo udevadm control --reload
```

The rule gives local users read and write access to the four settings
files for the supported USB IDs when bound to `tmff2` or
`hid-tmff-new`. The corresponding Oversteer permissions rule can also
provide access.

```sh
lsmod | grep hid_tmff_new
ls -l /sys/bus/hid/drivers/tmff2/
```

Look for a device starting with `0003:044F:B66D.`, `B66E.`, or
`B66F.` for a T300RS, or `0003:044F:B696.` for a T248. Some driver
versions use `/sys/bus/hid/drivers/hid-tmff-new/` instead. After binding,
the device should have writable `range`, `gain`, `spring_level`, and
`damper_level` files. If it appears as **Offline** in the app, check
the USB ID and the driver directory first.

## Build and desktop integration

Use the [Linux quick start](../README.md#quick-start-on-linux) to build
and install the app for your account. Choose Qt 6 for current Plasma,
Qt 5 for older systems, or Qt 4.8 for KDE 4 with the corresponding
`-DT150_QT_MAJOR=6`, `5`, or `4` configure option.

The install adds **Thrustmaster Wheel Control** to the application
menu. The program can also be run directly from the build directory as
`./t150-control`. Run it from the desktop session as your own user.

To start it in the system tray at login, run from the repository root:

```sh
install -Dm644 app/t150-control-autostart.desktop \
  "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/t150-control.desktop"
```

On Plasma, opening the launcher a second time brings back the existing
window. Closing the window hides it in the tray when a tray is
available. Use the steering-wheel tray menu to quit. The app remembers
the **Appearance** choice.

## Apply settings and save profiles

- Select the wheel and choose a game. **Apply to wheel** sends the
  displayed driver settings. **Read wheel** switches to the live values.
- Use the **In-game settings** tab to configure the game. On the T248,
  set **ROT**, **FORCE**, and **FFB** on the wheel as shown in the guide.
  Match the in-game calibration angle to the wheel’s applied rotation.
  The guide link includes instructions for wheel binding and calibration.
- For per-car rotation, leave **Keep the wheel’s current rotation**
  checked or clear it and enter the angle for that car. If a preset
  requests a fixed angle beyond the selected driver’s limits, the app
  shows the effective angle.
- Use **Save profile** to keep your own changes. T150/TMX profiles share
  their existing group. T300RS and T248 each have a separate group.
  When no wheel is connected, choose an offline model to browse the
  catalog and prepare a profile.
- Some `hid-tmff2` versions expose shared gain and effect scales for
  wheels bound to the same module. A write to one wheel can change those
  scales for another. For independent verification, test one wheel at a time.

### Game preset catalogs

| Models | Bundled catalog | Guide series |
| --- | --- | --- |
| T150 and TMX | [game-presets.xml](../app/game-presets.xml) | TMX / T150 |
| T300RS | [game-presets-t300rs.xml](../app/game-presets-t300rs.xml) | TX / T300 |
| T248 | [game-presets-t248.xml](../app/game-presets-t248.xml) | T248 |

The catalogs are Qt resources and work offline. The app uses the
guide’s wheel-side rotation and overall gain, spring and damper scales
where the driver exposes those controls. In-game force feedback values
appear separately from global driver settings. For example, the T300RS
preset for **GRID 2** applies 180° and 75% global gain. The T248
**Assetto Corsa Competizione** preset applies 65% global gain, keeps
the current rotation by default and lists the GT3 and GT4 angles.
[Game settings index](https://www.briankoponen.com/simracing.html)

When adding a title, use its stable game ID consistently across models
so the game selection and saved guide links survive device changes.
Record the original guide URL for the T300RS and T248. Set
`rotation="current"` when the guide leaves the angle to the car on
those drivers. Use degrees for rotation and percentages for gain,
spring and damper. Keep game settings and physical menu values in
their own groups.

### Development checks

Run the app suite from the build directory with
`ctest --output-on-failure`. It checks the bundled catalogs, reference
values, model detection, per-car rotation, range validation and profile
isolation with temporary sysfs fixtures. It needs neither a connected
wheel nor administrator access.

Run `make test-encode` from the repository root to check the T150/TMX
packet encoder. Use `udevadm verify app/99-t150-control-tmff2.rules`
on systems with that udev command to check the packaged permissions rule.
