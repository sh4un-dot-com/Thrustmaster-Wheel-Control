#!/bin/sh
# Uninstall the T150/TMX driver, or select hid-tmff2 on Linux.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

case "${1:-}" in
-h|--help)
	echo "Usage: ./uninstall.sh [--hid-tmff2]"
	echo "Default: T150/TMX. --hid-tmff2: T300RS/T248 on Linux."
	exit 0
	;;
""|--hid-tmff2) ;;
*)
	echo "Unknown option: $1. See ./uninstall.sh --help." >&2
	exit 2
	;;
esac
if [ "$#" -gt 1 ]; then
	echo "Usage: ./uninstall.sh [--hid-tmff2]" >&2
	exit 2
fi

os=$(uname -s)
case "$os" in
FreeBSD)
	if [ "${1:-}" = "--hid-tmff2" ]; then
		echo "hid-tmff2 requires Linux." >&2
		exit 1
	fi
	exec "$SCRIPT_DIR/freebsd/uninstall.sh" "$@"
	;;
Linux)
	if [ "${1:-}" = "--hid-tmff2" ]; then
		shift
		exec bash "$SCRIPT_DIR/packaging/hid-tmff2/driver.sh" uninstall "$@"
	fi
	;;
*)
	echo "Unsupported OS: $os (Linux and FreeBSD only)" >&2
	exit 1
	;;
esac

if [ -z "${BASH_VERSION:-}" ]; then
	if command -v bash >/dev/null 2>&1; then
		exec bash "$SCRIPT_DIR/uninstall.sh" "$@"
	fi
	echo "bash is required on Linux." >&2
	exit 1
fi

set -euo pipefail

if [ "${EUID}" -ne 0 ]; then
	echo "You are not running this script as root!"
	exit 1
fi

rmmod hid_t150 2>/dev/null || true

if command -v dkms >/dev/null 2>&1; then
	old_vers=$(dkms status 2>/dev/null | awk -F', ' '/^t150\// {split($1, parts, "/"); print parts[2]}' || true)
	if [ -n "$old_vers" ]; then
		IFS=$'\n'
		for version in $old_vers
		do
			[ -n "$version" ] || continue
			dkms remove -m t150 -v "$version" --all || true
		done
		unset IFS
	fi
	rm -rf /usr/src/t150-*
fi

rm -f /etc/udev/rules.d/10-t150.rules \
	/etc/udev/rules.d/99-t150-defaults.rules \
	/etc/modules-load.d/hid-t150.conf \
	/etc/modprobe.d/hid-t150.conf \
	/usr/lib/udev/hid-t150-rebind \
	/usr/bin/t150-preset

# Package-owned copies from the Fedora RPM
rm -f /usr/lib/udev/rules.d/10-t150.rules \
	/usr/lib/modules-load.d/hid-t150.conf \
	/usr/lib/modprobe.d/hid-t150.conf

# Current-kernel extra module from `make install` (plain or zstd-compressed)
KVER=$(uname -r)
rm -f "/lib/modules/$KVER/extra/hid-t150/hid-t150.ko" \
	"/lib/modules/$KVER/extra/hid-t150/hid-t150.ko.zst" \
	"/lib/modules/$KVER/extra/hid-t150.ko" \
	"/lib/modules/$KVER/extra/hid-t150.ko.zst" \
	"/lib/modules/$KVER/updates/dkms/hid-t150.ko" \
	"/lib/modules/$KVER/updates/dkms/hid-t150.ko.zst" \
	"/lib/modules/$KVER/kernel/drivers/input/joystick/hid-t150.ko" \
	"/lib/modules/$KVER/kernel/drivers/input/joystick/hid-t150.ko.zst"
rmdir "/lib/modules/$KVER/extra/hid-t150" 2>/dev/null || true
depmod -a "$KVER" || true

udevadm control --reload || true

echo "hid-t150 uninstalled."
