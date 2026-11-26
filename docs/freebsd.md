# FreeBSD T150 and TMX driver

FreeBSD uses `ht150.ko`, a hidbus module for `044f:b677` / `044f:b67f`, plus
`ht150init` for the `044f:b65d` boot identity (same GET 73 / SET 83
sequence as Linux `hid-thrustmaster`).

It has **not** been hardware-tested on FreeBSD in this tree. Packet
encode in `common/` matches the Linux driver that *was* tested.

Needs:

- FreeBSD 13.1+ (usbhid `USB_REQUEST` ioctl for vendor GET/SET)
- Kernel source (`/usr/src/sys` or `SYSDIR`) to build the kmod
- `hw.usb.usbhid.enable=1` in `/boot/loader.conf` (required on 14;
  15 defaults usbhid on)
- `EVDEV_SUPPORT` in the kernel (GENERIC has it)

```sh
sudo ./install.sh
```

That builds `/boot/modules/ht150.ko`, installs `ht150ctl` and a devd
snippet, appends `hw.usb.usbhid.enable=1` if missing, and adds `ht150`
to `kld_list`. Reboot the first time usbhid is enabled. If the wheel is
already plugged when you `kldload ht150`, unplug and replug so hidbus
re-probes (`ht150` beats `hgame` at `BUS_PROBE_DEFAULT`).

Put the user in group `games` so `/dev/input/event*` is writable (same
as `hgame`):

```sh
sudo pw groupmod games -m "$USER"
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
