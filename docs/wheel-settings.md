# Thrustmaster Wheel Control on Linux

The desktop app uses the running wheel driver's sysfs controls. The
T150 and TMX use `hid-t150`. The T300RS and T248 use the bundled
`hid-tmff2` driver. [Supported wheels and quick start](../README.md)

## T300RS and T248 driver setup

Unplug your wheel and install the
[matching kernel headers and compiler](linux-driver.md#dependencies).
In the extracted source directory, run

```sh
sudo ./install.sh --hid-tmff2
```

The sources include `hid-tmff-new` for force feedback and `hid-tminit-new`
and `usb-tminit-new` for initialization. DKMS rebuilds the modules when
matching headers are available for a new kernel. Without DKMS, rerun
the installer after a kernel update. On Clang-built kernels such as
CachyOS, install the matching LLVM toolchain.
[Bundled upstream revisions and licenses](../third-party/UPSTREAM.md)

The installer reuses a complete existing installation, such as the
AUR package, and adds the app's settings permissions.
[AUR package](https://aur.archlinux.org/packages/hid-tmff2-dkms-git) ·
[Upstream setup](https://github.com/Kimplul/hid-tmff2#installation)

For a new bundled installation, the installer configures Linux to prefer
`hid-tminit-new` over the stock `hid-thrustmaster` module on hotplug.
Both use the same driver name, and `hid-tminit-new` also initializes
the T150. Reboot if the installer reports that the stock module is
already loaded. A stock initializer built into the kernel stays in use.
Systems that enforce module signing need a trusted signature for these
modules. [Upstream module and Secure Boot notes](https://github.com/Kimplul/hid-tmff2#installation)

Reconnect the wheel so udev applies settings permissions. The rule
allows writes to `range`, `gain`, `spring_level`, and `damper_level` for
the supported USB IDs bound to the driver.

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

To remove the files managed by the Wheel Control installer, unplug
the wheel and run

```sh
sudo ./uninstall.sh --hid-tmff2
```

Uninstall removes the bundled build, its udev rule, and the initializer
preference. Use your package manager to remove a driver installed
through it.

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
