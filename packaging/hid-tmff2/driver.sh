#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob

if [[ $# -ne 1 || ( $1 != install && $1 != uninstall ) ]]; then
	echo "Usage: ./install.sh --hid-tmff2 or ./uninstall.sh --hid-tmff2" >&2
	exit 2
fi
if (( EUID != 0 )); then
	echo "Run as root." >&2
	exit 1
fi

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
project_dir=$(cd -- "$script_dir/../.." && pwd)
package=wheel-control-hid-tmff2
version=0.83.de19c2c
kernel=$(uname -r)
kernel_build="/lib/modules/$kernel/build"
module_dir="/lib/modules/$kernel/extra/$package"
dkms_dir="/usr/src/$package-$version"
rule=/etc/udev/rules.d/99-wheel-control-hid-tmff2.rules
initializer=/etc/modprobe.d/wheel-control-hid-tmff2.conf
modules=(hid_tmff_new hid_tminit_new usb_tminit_new)

install -d /run/lock
exec 9>"/run/lock/$package.lock"
flock 9

use_dkms() {
	[[ -f "$dkms_dir/dkms.conf" ]] ||
		{ [[ ! -d "$module_dir" ]] && command -v dkms >/dev/null; }
}

remove_driver() {
	local dir old_version module
	local sources=(/usr/src/"$package"-*/dkms.conf)
	if (( ${#sources[@]} )) && ! command -v dkms >/dev/null; then
		echo "Install DKMS to remove the Wheel Control DKMS driver." >&2
		return 1
	fi
	if [[ -d "$module_dir" ]] || { (( ${#sources[@]} )) &&
		[[ $(dkms status -m "$package" -k "$kernel") == *": installed"* ]]; }; then
		for module in "${modules[@]}"; do
			if [[ -d "/sys/module/$module" ]]; then
				rmmod "$module"
			fi
		done
	fi
	for dir in "${sources[@]}"; do
		dir=${dir%/dkms.conf}
		old_version=${dir##*/"$package"-}
		if [[ -n $(dkms status -m "$package" -v "$old_version") ]]; then
			dkms remove -m "$package" -v "$old_version" --all
		fi
		rm -r -- "$dir"
	done
	for dir in /lib/modules/*/extra/"$package"; do
		rm -r -- "$dir"
		old_version=${dir%/extra/"$package"}
		depmod -a "${old_version##*/}"
	done
	rm -f -- "$rule" "$initializer"
	udevadm control --reload
	echo "Removed Wheel Control's hid-tmff2 installation. Reconnect the wheel."
}

if [[ $1 == uninstall ]]; then
	remove_driver
	exit
fi

found=0
for module in "${modules[@]}"; do
	if modinfo -k "$kernel" "$module" >/dev/null 2>&1; then
		(( ++found ))
	fi
done

if [[ -d "$module_dir" || -f "$dkms_dir/dkms.conf" ]]; then
	managed=true
elif (( found == ${#modules[@]} )); then
	managed=false
	echo "Using the installed hid-tmff2 modules."
elif (( found )); then
	echo "An incomplete hid-tmff2 installation already exists. Repair or remove it with its original installer." >&2
	exit 1
elif command -v dkms >/dev/null && [[ -n $(dkms status -m hid-tmff2) ]]; then
	echo "The existing hid-tmff2 DKMS package has no build for $kernel. Rebuild that package for this kernel." >&2
	exit 1
else
	managed=true
fi

if "$managed"; then
	if [[ ! -d "$kernel_build" ]]; then
		echo "Install the kernel headers for $kernel. See docs/linux-driver.md." >&2
		exit 1
	fi
	upstream="$project_dir/third-party/hid-tmff2"
	work=$(mktemp -d)
	dkms_stage=
	trap 'rm -r -- "$work"; if [[ -n "$dkms_stage" ]]; then rm -r -- "$dkms_stage"; fi' EXIT
	mkdir "$work/source"
	cp -a "$upstream/." "$work/source/"
	cp "$script_dir/build.mk" "$work/source/wheel-control.mk"

	if use_dkms; then
		if ! command -v dkms >/dev/null; then
			echo "Install DKMS to update the existing Wheel Control driver." >&2
			exit 1
		fi
		if [[ ! -f "$dkms_dir/dkms.conf" ]]; then
			{
				printf 'PACKAGE_NAME="%s"\nPACKAGE_VERSION="%s"\n' "$package" "$version"
				cat "$script_dir/dkms.conf"
			} > "$work/source/dkms.conf"
			install -d /usr/src
			dkms_stage=$(mktemp -d "/usr/src/.$package.XXXXXX")
			cp -a "$work/source/." "$dkms_stage/"
			chmod 755 "$dkms_stage"
			mv -T -- "$dkms_stage" "$dkms_dir"
			dkms_stage=
		fi
		if [[ -z $(dkms status -m "$package" -v "$version") ]]; then
			dkms add -m "$package" -v "$version"
		fi
		dkms install -m "$package" -v "$version" -k "$kernel"
	else
		make -C "$work/source" -f wheel-control.mk KDIR="$kernel_build"
		make -C "$work/source" -f wheel-control.mk KDIR="$kernel_build" \
			INSTALL_MOD_PATH="$work" DEPMOD=true stage-modules
		install -d "$module_dir"
		install -m 644 "$work$module_dir/"*.ko* "$module_dir/"
		depmod -a "$kernel"
	fi
fi

install -D -m 644 "$project_dir/app/99-t150-control-tmff2.rules" "$rule"
udevadm control --reload
modprobe -a hid_tmff_new usb_tminit_new

if "$managed"; then
	# Both HID initializers register as hid-thrustmaster. The upstream
	# replacement also handles the T150 boot identity.
	if [[ $(modinfo -k "$kernel" -F filename hid_thrustmaster 2>/dev/null || true) == "(builtin)" ]]; then
		echo "The kernel has a built-in HID initializer. Keeping it for T150 and T300RS initialization."
	else
		if [[ -d /sys/module/hid_thrustmaster ]]; then
			echo "Reboot to switch from the active Linux HID initializer to hid-tminit-new."
		else
			modprobe hid_tminit_new
		fi
		install -d /etc/modprobe.d
		printf '# Prefer the bundled HID initializer on USB hotplug.\nblacklist hid_thrustmaster\n' > "$initializer"
	fi
fi
echo "Reconnect your T300RS or T248, then open Thrustmaster Wheel Control."
