# FreeBSD T150 and TMX driver

FreeBSD uses `ht150.ko`, a hidbus module for `044f:b677` / `044f:b67f`, plus
`ht150init` for the `044f:b65d` boot identity (same GET 73 / SET 83
sequence as Linux `hid-thrustmaster`).

The module build, load, and uninstall were verified on FreeBSD
14.4-RELEASE amd64 in a virtual machine. Hardware validation on FreeBSD
is pending. Packet encoding in `common/` matches the Linux driver tested
on the T150RS.

## Install

Download and extract the [project source archive](install.md). The
driver uses `usbhid` vendor requests available since FreeBSD 13.1 and
requires `EVDEV_SUPPORT`, which the GENERIC kernel includes.

You need the kernel source for the running kernel. Select the `src`
component when installing FreeBSD, or obtain it separately. For an
unmodified release kernel, download its `src.txz` from the FreeBSD
release directory for your version and architecture. Check your running
version with `freebsd-version -r` and compare the archive's SHA-256 to
the release directory's `MANIFEST` before extracting. For an amd64
FreeBSD 14.4-RELEASE system, run these commands in a root `sh` shell.

```sh
fetch https://download.freebsd.org/releases/amd64/14.4-RELEASE/src.txz
fetch https://download.freebsd.org/releases/amd64/14.4-RELEASE/MANIFEST
test "$(sha256 -q src.txz)" = "$(awk '$1 == "src.txz" {print $2}' MANIFEST)" &&
    tar -xpf src.txz -C /
```

For a patched or custom kernel, use the matching FreeBSD source tree.
The driver installer uses `/usr/src/sys` by default. Set `SYSDIR` to
the matching `sys` directory if you keep the source elsewhere.
[FreeBSD release downloads](https://download.freebsd.org/releases/) ·
[FreeBSD source guide](https://docs.freebsd.org/en/books/handbook/mirrors/#git)

From the extracted project directory, start a root shell with `su -m root`
and run `./install.sh`. If `sudo` is installed, use `sudo ./install.sh`.

The installer builds `/boot/modules/ht150.ko`, installs `ht150ctl` and a
devd rule, configures `usbhid` and adds `ht150` to `kld_list`. Reboot the
first time usbhid is enabled. If the wheel is already connected, unplug
and replug it so hidbus re-probes the device.

To give your regular account access to `/dev/input/event*`, run
`pw groupmod games -m your-login` as root with your login name. Sign out
and back in for the new group membership to take effect.

On FreeBSD versions that create the wheel node as `root:wheel` with
mode `0600`, look up the wheel with
`sysctl kern.evdev.input | grep -i thrustmaster`. As root, run
`chgrp games /dev/input/eventN` and `chmod 660 /dev/input/eventN` with
the event number for your wheel. Repeat after reconnecting it.

```sh
ht150ctl
ht150ctl range 900
ht150ctl preset drift
ht150ctl test on     # canned sine; `ht150ctl test off` to stop
sysctl dev.ht150
```

| Sysctl | Values | Description |
|--------|--------|-------------|
| `dev.ht150.N.wheel.range` | 270–1080 (TMX max 900) | Rotation in degrees |
| `dev.ht150.N.wheel.gain` | 0–65535 | Global FFB intensity |
| `dev.ht150.N.wheel.autocenter` | 0–65535 | Hardware spring-back |
| `dev.ht150.N.wheel.enable_autocenter` | 0 / 1 | Keep hardware autocenter |
| `dev.ht150.N.wheel.spring_level` | 0–100 | Scale applied to `FF_SPRING` |
| `dev.ht150.N.wheel.damper_level` | 0–100 | Scale applied to `FF_DAMPER` |
| `dev.ht150.N.wheel.preset` | name or `custom` | Apply a feel preset |
| `dev.ht150.N.wheel.presets` | tokens, read-only | Available preset names |
| `dev.ht150.N.wheel.test_ff` | write 1 / 0 | Play or stop a test sine |
| `dev.ht150.N.wheel.firmware_version` | read-only | Vendor GET 86 byte 1 |
| `dev.ht150.N.wheel.max_range` | read-only | 1080 or 900 |
| `hw.ht150.preset` | name | Plug-in default (`sim`); tunable |

**Game FFB through `/dev/input/event*` does not work on stock
FreeBSD.** In-tree evdev fakes `EVIOCSFF` / `EVIOCGEFFECTS` and reports
no `EV_FF` bits, so SDL never uploads effects. Axes, buttons, and
sysctl / `ht150ctl` FFB are the working path. This tree does not patch
evdev.

```sh
make -C freebsd          # on FreeBSD, with /usr/src/sys
sudo make -C freebsd install
```

## Troubleshooting

**FreeBSD, no `/dev/input/event*` for the wheel.** Enable usbhid and
reboot: `sysctl hw.usb.usbhid.enable` should be `1`.
`kldstat -v | grep ht150` should list the module.

**FreeBSD, game has no FFB.** Stock evdev stubs `EVIOCSFF`. Use
`ht150ctl test on` to confirm the USB path.
