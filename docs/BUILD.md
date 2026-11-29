# Building Debian A312

## Kernel

The complete patched Linux source is in `kernel/linux/`.

Required: LLVM/Clang, LLD, make, bc, bison, flex,
kernel build dependencies, mkimage and firmware.

Provide a firmware directory containing the files
specified by CONFIG_EXTRA_FIRMWARE in kernel.config.

Build:

    ./scripts/build-kernel.sh /tmp/a312-kernel /path/to/firmware

The supplied production DTB was tested on A312 hardware.
Its decompiled DTS is provided alongside it.

Rebuilt artifacts may differ from the original binaries.
Validate every rebuilt kernel before installation.

## Bootloader

SDK source:
https://github.com/glinuz/hi3798mv100

Use the exact commit in bootloader/SDK_COMMIT.
Use a separate, disposable checkout with the SDK toolchain
and a compatible build environment supporting 32-bit x86 tools.

    ./scripts/build-bootloader.sh /path/to/sdk production

For the baseline-only recovery loader:

    ./scripts/build-bootloader.sh /path/to/sdk recovery

The build command modifies that SDK checkout, not the TV box.
The complete proprietary SDK is not bundled here.

## Debian

rootfs/overlay contains the hardware service scripts.

Use the CPUFreq and HWMON modules built for the exact kernel
release, and regenerate their SHA256SUMS when rebuilding.

The clean Debian rootfs in RC1 was prepared from Debian 12
ARMHF using the tested root filesystem and hardware overlay.

Full clean-room rootfs and installer reproduction
remain under development.

## Installation

See INSTALL-SD.md and the existing rescue scripts.

The current RC1 archive is an eMMC installation payload,
not a directly bootable SD-card image.
