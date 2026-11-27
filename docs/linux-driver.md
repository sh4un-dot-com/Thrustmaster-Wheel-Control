# Linux T150 and TMX driver

`hid-t150` is the Linux force-feedback driver for the T150, T150RS and
TMX. Run the commands below from the repository root. The desktop
application and the T300RS/T248 setup are covered separately.
[Project README](https://github.com/sh4un-dot-com/t150_driver_x) ·
[Desktop app guide](https://github.com/sh4un-dot-com/t150_driver_x/blob/master/docs/wheel-settings.md)

## Hardware and initialization

| Wheel | USB ID after init | Rotation | Mode / init |
|-------|-------------------|----------|-------------|
| T150 / T150RS | `044f:b677` | 270°–1080° | Slide the switch to **PS3** before plugging in |
| TMX | `044f:b67f` | 270°–900° | Linux: [initialize the TMX](#initialize-a-tmx-on-linux). FreeBSD: `ht150init` in `ht150.ko` |

A T150 first appears as boot identity `044f:b65d` (“Thrustmaster FFB
Wheel”). From Linux 5.13 the in-tree `hid-thrustmaster` driver sends
vendor GET 73 / SET 83 and the wheel re-enumerates as `044f:b677`. This
out-of-tree module then owns FFB and the Oversteer knobs. TMX init is
still a separate step on Linux.

Always plug the wheel **directly** into a USB port on the machine.

### Initialize a TMX on Linux

[Download and extract tmdrv](https://github.com/her001/tmdrv/archive/refs/heads/master.tar.gz).
Install Python 3, its libusb1 bindings, and the joystick tools.

```sh
# Arch Linux / CachyOS
sudo pacman -S python-libusb1 joyutils

# Fedora
sudo dnf install python3-libusb1 linuxconsoletools

# Debian / Ubuntu
sudo apt install python3-usb1 joystick
```

With the TMX connected, run this from the extracted tmdrv directory.

```sh
sudo python3 tmdrv.py -d thrustmaster_tmx
```

The wheel should re-enumerate as `044f:b67f`. The `hid-t150` driver
provides force feedback after initialization.
[tmdrv usage](https://github.com/her001/tmdrv#usage)

## Install the driver

Download and extract the [release source archive](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/releases/latest) first.
Needs matching kernel headers and a compiler. Clang-built kernels
(CachyOS and some custom kernels) are detected from
`CONFIG_CC_IS_CLANG`; the Makefile then passes `LLVM=1`. Stock Fedora
uses GCC. On Clang-built kernels, use the system Clang/LLVM toolchain
that matches the running kernel.

```sh
sudo ./install.sh
```

On Linux the script:

1. Builds the module — DKMS when `dkms` is installed, otherwise for the
   running kernel only (`extra/hid-t150`)
2. Installs udev rules, `/usr/lib/udev/hid-t150-rebind`,
   `modules-load.d`, and `modprobe.d`
3. Relabels those files with `restorecon` when SELinux is present
4. Loads `hid-t150` and rebinds any already-plugged T150/TMX
5. Prints a MOK reminder when `mokutil` says Secure Boot is on

### Dependencies

```sh
# Stock Arch kernel
sudo pacman -S linux-headers gcc make

# Standard CachyOS kernel
sudo pacman -S linux-cachyos-headers clang llvm lld make
sudo pacman -S dkms                            # optional, recommended

# Fedora / RHEL / CentOS Stream / Rocky / Alma
sudo dnf install kernel-devel-$(uname -r) gcc make elfutils-libelf-devel
sudo dnf install dkms                          # optional, recommended

# Debian / Ubuntu
sudo apt install linux-headers-$(uname -r) gcc make
sudo apt install dkms                          # optional, recommended
```

Install DKMS if you want the module rebuilt on kernel upgrades.
Without it, run `sudo ./install.sh` again after a kernel update.

### Unsigned modules

Distro kernels are signed; headers do not ship a private key. A
`sign-file: certs/signing_key.pem` line during `modules_install` is
normal. The module still installs (often as `hid-t150.ko.zst`).

When `module.sig_enforce=0` (CachyOS default) the unsigned module
loads and `dmesg` may report `module verification failed: signature
and/or required key missing` and taint the kernel. That is expected.

With **Secure Boot** the module will not load until a Machine Owner
Key is enrolled (see Fedora below).

### Confirm the driver owns the wheel

```sh
lsmod | grep hid_t150
ls /sys/bus/hid/drivers/hid-t150
dmesg | grep -i t150
./hid-t150/test_sysfs.sh
t150-preset
```

You want a hid name such as `0003:044F:B677.xxxx` under `hid-t150`,
`firmware_version` readable, and `capabilities/ff` non-zero on the
input device.

```sh
ls -l /sys/bus/hid/devices/0003:044F:B677.*/driver
# .../drivers/hid-t150
```

Force feedback: `fftest /dev/input/eventN` from linuxconsole tools, or
any game that uses Linux FF (SDL, Proton with the Linux evdev path,
Oversteer’s test).

Uninstall:

```sh
sudo ./uninstall.sh
```

### Manual build

```sh
make
sudo insmod hid-t150/hid-t150.ko
sudo /usr/lib/udev/hid-t150-rebind 0003:044F:B677.xxxx
```

`insmod` alone leaves an already-probed wheel on `hid-generic`. Prefer
`install.sh`. The hid kernel name is under `/sys/bus/hid/devices`.

Host-side packet-size / encode check (no kernel headers):

```sh
make test-encode
```

## Driver features and limits

### Working (verified on the T150RS above)

- Wheel, pedals, and buttons through the normal HID input path
- HID descriptor fuzz/flat cleared so there is no fake center deadzone
- Force feedback uploaded from a workqueue (safe from input IRQ / atomic
  `set_gain` / `playback` context)
  - `FF_GAIN`, `FF_AUTOCENTER`
  - `FF_CONSTANT` (attack/fade envelopes, direction via a Q15 sine)
  - `FF_SINE`, `FF_SAW_UP`, `FF_SAW_DOWN`
  - `FF_SPRING`, `FF_DAMPER` (scaled by `spring_level` / `damper_level`, default 100)
  - `FF_RUMBLE` rewritten as a short east-facing sine (period 50)
- Up to **9** simultaneous effects. Packet IDs are 8-bit
  (`id * 0x1c + 0x1c`); id 9 overflows
- Sysfs knobs compatible with [Oversteer](https://github.com/berarma/oversteer)
- Firmware version from vendor GET request 86 (byte 1)
- Automatic rebind off `hid-generic` so FFB is actually available
- Named wheel-feel presets (`sim` default, plus arcade/street/offroad/rally/drift/truck)

`hid-generic` matches every HID device, and T150/TMX are not on the
in-tree `HID_QUIRK_HAVE_SPECIAL_DRIVER` list. Without the udev helper
the wheel shows up as a joystick with `ff=0`.
`/usr/lib/udev/hid-t150-rebind` unbinds `hid-generic` and binds
`hid-t150`.

### Known gaps

- `firmware_upgrade` always returns `-EOPNOTSUPP`. Use Thrustmaster’s
  Windows updater if you need a firmware flash.
- `FF_FRICTION` and `FF_INERTIA` are **not advertised** and not
  implemented. Spring and damper commit codes (`0x4040`, `0x4041`) are
  known from USB captures. Friction/inertia would need their own commit
  codes from a Windows capture; guessing them is unsafe. Games that
  query `EV_FF` skip those two types. Typical racing FFB (constant,
  periodic, spring, damper, rumble) does not need them.
- Vendor GET 86 often returns a **short** IN (firmware in byte 1, not a
  full 8-byte settings block). Probe still reads firmware when it can,
  then applies the **sim** feel preset (full rotation, 100% gain, hardware
  autocenter off while a game is open). Switch with `t150-preset` or the
  sysfs `preset` knob. After that, sysfs reads use the driver’s cache.
  Writes always go out on interrupt OUT.

## T150RS hardware validation

The T150RS was physically tested with the following Linux setup.

| Item | Value |
|------|--------|
| Host | CachyOS Linux 7.3.0-4-cachyos (`x86_64`, Clang-built kernel) |
| Wheel | Thrustmaster T150RS, firmware **35**, mode switch **PS3** |
| USB ID after init | `044f:b677` |
| HID device | `0003:044F:B677.0028` bound to **hid-t150** |
| Input | `Thrustmaster Thrustmaster T150RS` (`input94`) |
| Sysfs | `firmware_version=35`, `range=1080`, `gain=65535`, `spring_level=100`, `damper_level=100` |
| FFB bits | `FF_GAIN`, `FF_AUTOCENTER`, `FF_PERIODIC`, `FF_SINE`, `FF_SAW_UP`, `FF_SAW_DOWN`, `FF_RUMBLE`, `FF_CONSTANT`, `FF_SPRING`, `FF_DAMPER` |

On that host the wheel enumerates, `hid-generic` is stolen by the udev
rebind helper, axes/buttons report, sysfs knobs read and write, and
Linux force-feedback uploads go out on the interrupt OUT endpoint.

| Platform | Driver | Hardware-tested in this tree |
|----------|--------|------------------------------|
| CachyOS / Arch Linux | `hid-t150` | **Yes** — T150RS firmware 35 |
| Fedora / RHEL-like | same `hid-t150` kmod | Install/DKMS/SELinux/Secure Boot support is in-tree; no Fedora box was used here |
| Other Linux | same kmod | Expected to match CachyOS if headers and udev work |
| FreeBSD 13.1+ | `ht150.ko` | Installer and module load verified on 14.4-RELEASE amd64 in a VM. Physical wheel testing is pending. |

## Sysfs and Oversteer

Attributes live on the **HID** device, not the input node:

```
/sys/bus/hid/devices/0003:044F:B677.*/
/sys/bus/hid/devices/0003:044F:B67F.*/
```

`dmesg` prints the path, for example:

```
hid-t150 0003:044F:B677.0028: T150/TMX wheel ready
```

The kernel forbids world-writable `DEVICE_ATTR` modes, so the driver
creates knobs as `0664` and udev chmods them to `0666` after bind.
Oversteer can then write them as a normal user.

| Attribute | Values | Description |
|-----------|--------|-------------|
| `range` | 270–1080 (TMX max 900) | Wheel rotation in degrees |
| `gain` | 0–65535 | Global FFB intensity |
| `autocenter` | 0–65535 | Hardware spring-back strength |
| `enable_autocenter` | `y` / `n` | Keep hardware autocenter while a game has the device open |
| `spring_level` | 0–100 | Scale applied to `FF_SPRING` |
| `damper_level` | 0–100 | Scale applied to `FF_DAMPER` |
| `preset` | name or `custom` | Apply a feel preset; reads back `custom` after a manual tweak |
| `presets` | tokens, read-only | `sim arcade street offroad rally drift truck` |
| `firmware_version` | integer, read-only | Firmware from vendor GET 86 |
| `max_range` | 1080 or 900, read-only | Hardware maximum rotation |
| `settings_cache_age_ms` | integer or `-1` | Age of the cached settings |
| `supported_ff_effects` | tokens, read-only | Effects this driver exposes |
| `reload_settings` | write-only, root | Force a vendor GET (short reads still succeed) |
| `firmware_upgrade` | write-only | Always `-EOPNOTSUPP` |

Reads use a 300 ms cache so Oversteer polling does not hammer USB.
Writes go to the wheel immediately and update the cache.

Oversteer drives `range`, `gain`, `autocenter`, `spring_level`, and
`damper_level`. After Oversteer writes those, `preset` reads `custom`
until you apply a named preset again.

### Wheel-feel presets

Plug-in default is **sim**. The T150 only exposes rotation, global gain,
hardware autocenter, and scales for game-sent spring/damper, so these
change lock-to-lock and how strongly the wheel centers or resists — they
are not per-game FFB files.

| Preset | Range | Gain | Center in-game | Spring | Damper | Intended for |
|--------|-------|------|----------------|--------|--------|--------------|
| `sim` | 1080° (900° on TMX) | 100% | off | 100 | 100 | ACC, iRacing, Assetto Corsa, rF2, LMU |
| `arcade` | 270° | 100% | on (40%) | 100 | 30 | Arcade racers, karts |
| `street` | 540° | 90% | off | 60 | 45 | NFS, Forza Horizon, open-world |
| `offroad` | 540° | 100% | off | 50 | 75 | Off-road, heavier chatter filtering |
| `rally` | 540° | 90% | off | 25 | 35 | Dirt Rally, WRC |
| `drift` | 360° | 80% | off (0) | 0 | 20 | Drift: fast countersteer, no snap-back |
| `truck` | 1080° | 70% | off | 70 | 80 | ETS2, ATS |

```sh
t150-preset              # current knobs + list
t150-preset list
t150-preset drift
# Replace 0003:044F:B677.0028 with the HID ID for your wheel.
echo rally > /sys/bus/hid/devices/0003:044F:B677.0028/preset
```

udev chmods `preset` to `0666`, so a logged-in user can switch without
root. Tweaking an individual knob (or Oversteer) leaves `preset` as
`custom`. Writing a name reapplies the whole set.

Change the plug-in default with a module parameter or udev:

```
# /etc/modprobe.d/hid-t150.conf
options hid-t150 preset=drift
```

```
# /etc/udev/rules.d/99-t150-defaults.rules
SUBSYSTEM=="hid", DRIVER=="hid-t150", ATTR{preset}="arcade"
```

### Plug-in defaults

`install.sh` copies a commented template to
`/etc/udev/rules.d/99-t150-defaults.rules`. The driver already applies
`sim` on probe. Uncomment a `ATTR{preset}=` line (or the individual
knobs) and:

```sh
sudo udevadm control --reload
sudo udevadm trigger
```

## Fedora and RHEL packaging

Same Linux kmod. Install headers for the **running** kernel
(`uname -r` must match `kernel-devel`).

```sh
sudo dnf install kernel-devel-$(uname -r) gcc make elfutils-libelf-devel dkms
sudo ./install.sh
```

Build the DKMS RPM from the extracted sources:

```sh
sudo dnf install rpm-build systemd-rpm-macros
./packaging/fedora/build-rpm.sh
sudo dnf install ~/rpmbuild/RPMS/noarch/t150-dkms-*.rpm
```

`install.sh` and the RPM run `restorecon` on
`/usr/lib/udev/hid-t150-rebind` so SELinux allows udev to execute it.

**Secure Boot:** enroll the DKMS MOK, reboot, and finish enrollment in
the MOK manager:

```sh
sudo mokutil --import /var/lib/dkms/mok.pub
```

`install.sh` prints this when `mokutil --sb-state` says Secure Boot is
on. Until the key is enrolled, `dmesg` will say the module is unsigned
and it will not load.

**Silverblue / Kinoite / ostree:** DKMS and writing under `/usr` are a
poor fit. Use Workstation, a VM, or layer the RPM with `rpm-ostree` at
your own risk.

## Troubleshooting

**Joystick works, FFB does not.** The device is still on `hid-generic`.

```sh
ls -l /sys/bus/hid/devices/0003:044F:B677.*/driver
# Use the HID ID for the device shown above.
sudo /usr/lib/udev/hid-t150-rebind 0003:044F:B677.0028
```

The driver symlink should end in `hid-t150`.

**Wheel stays `044f:b65d`.** T150 owners should switch to PS3 mode,
unplug, and reconnect. Check `dmesg | grep -i thrust` for
`hid-thrustmaster`. For a TMX, [run tmdrv](#initialize-a-tmx-on-linux).

**Module missing after a reboot or kernel update.**
`lsmod | grep hid_t150` empty: `sudo ./install.sh` again. Install
`dkms` so upgrades rebuild it.

**`sign-file: certs/signing_key.pem` during install.** Distro kernel is
signed; headers have no private key. Harmless when
`module.sig_enforce` is `N`.

**Fedora, Secure Boot on, module missing.** Enroll the DKMS MOK
(`mokutil --import /var/lib/dkms/mok.pub`) and reboot.

**Fedora, udev rebind blocked by SELinux.** `install.sh` runs
`restorecon` on the helper. If it still fails:
`ausearch -m avc -ts recent | grep hid-t150`.
