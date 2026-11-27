# Downloads and installation

The source tree includes the Linux app, game presets, the Linux and
FreeBSD T150/TMX drivers, and the Linux `hid-tmff2` driver and initializer.

For a stable version, download the `thrustmaster-wheel-control-*.tar.gz`
asset and `SHA256SUMS` into the same directory. Check the archive from
that directory with `sha256sum -c SHA256SUMS` on Linux or
`sha256 -q thrustmaster-wheel-control-*.tar.gz` on FreeBSD. On FreeBSD,
compare the printed hash with the value in `SHA256SUMS`.
[Latest GitHub release](https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/releases/latest)

For the development version, use these commands to download the
current source tree. On Linux, install `curl` with your package manager
if needed.

```sh
curl -fL -o wheel-control.tar.gz https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/archive/refs/heads/master.tar.gz
```

On FreeBSD, use the built-in `fetch` command.

```sh
fetch -o wheel-control.tar.gz https://github.com/sh4un-dot-com/thustmaster-t150_driver_linux/archive/refs/heads/master.tar.gz
```

Extract the archive on either system. Use the name of the file you downloaded
in the `tar` command.

```sh
mkdir wheel-control
tar -xzf wheel-control.tar.gz -C wheel-control --strip-components=1
cd wheel-control
```

## Linux desktop app

Install the Qt 6 build packages for your distribution. For distributions
that package the Wayland platform plugin separately, install it to run
the app natively on Wayland. Debian and Ubuntu call it `qt6-wayland`.

```sh
# Arch Linux / CachyOS
sudo pacman -S cmake gcc make qt6-base

# Fedora
sudo dnf install cmake gcc-c++ make qt6-qtbase-devel

# Debian / Ubuntu
sudo apt update
sudo apt install cmake build-essential qt6-base-dev
```

Then follow the [app build and install commands](../README.md#quick-start-on-linux).
For a Qt 5 build, use `qt5-base` on Arch, `qt5-qtbase-devel` on Fedora,
or `qtbase5-dev` on Debian and Ubuntu, and set `-DT150_QT_MAJOR=5`.
For KDE 4, install Qt 4.8 development packages from your system's package
archive and set `-DT150_QT_MAJOR=4`. For example, Ubuntu 18.04 uses
`libqt4-dev` and `qt4-dev-tools`.

## Linux wheel drivers

- **T150 or TMX.** Install the [matching kernel headers and compiler](linux-driver.md#dependencies),
  then run `sudo ./install.sh` from the extracted directory. On Fedora
  you can also [build the DKMS RPM](linux-driver.md#fedora-and-rhel-packaging)
  from the same download. TMX owners also need a
  [wheel initializer](linux-driver.md#initialize-a-tmx-on-linux).
- **T300RS or T248.** Run `sudo ./install.sh --hid-tmff2` from the
  extracted directory. Install [matching kernel headers and compiler](linux-driver.md#dependencies)
  first if you need to build the driver.
  [T300RS and T248 setup and removal](wheel-settings.md#t300rs-and-t248-driver-setup)

## FreeBSD T150 and TMX

Use the [FreeBSD driver instructions](freebsd.md#install) to get the
matching FreeBSD kernel sources and install `ht150.ko` and `ht150ctl`.
The driver and command-line utility use the compiler and make shipped
with FreeBSD.
