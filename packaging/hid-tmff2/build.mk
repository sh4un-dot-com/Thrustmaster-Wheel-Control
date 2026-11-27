# Build the unmodified upstream sources with the running kernel's toolchain.
KDIR ?= /lib/modules/$(shell uname -r)/build
MODULE_DIR := extra/wheel-control-hid-tmff2

ifneq ($(shell grep -sl '^CONFIG_CC_IS_CLANG=y' "$(KDIR)/include/config/auto.conf" "$(KDIR)/.config"),)
export LLVM := 1
endif

include Makefile

.PHONY: stage-modules
stage-modules:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" INSTALL_MOD_DIR="$(MODULE_DIR)" modules_install
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/deps/hid-tminit" INSTALL_MOD_DIR="$(MODULE_DIR)" modules_install
