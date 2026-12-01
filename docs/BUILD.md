# Building Debian A312

## Current main branch: microSD HS25

The default build now selects `prod2-hs25.dtb`, with 4-bit SD High Speed,
a 25 MHz clock limit and 3.3 V signaling. See [microSD validation](MICROSD.md).
The existing RC5 installer image, rescue DTB and checksums are unchanged.
This is a source update, not a new installer release.

Set `A312_DTB=prod2` explicitly to select the historical RC5 DTB.

## RC5: Linux 6.12.114-fpt-a312-prod2

Built-in MV100 USB3 host and xHCI, SD1 plus USB3 DTB.
Native eMMC warm/cold boot and 5000 Mbps SuperSpeed enumeration passed.
A 64 MiB SuperSpeed read passed SHA256 verification on prod2.
USB2 compatibility and 128 MiB write/remount integrity passed in the
volatile driver trial. SuperSpeed write throughput is not validated.
The link rate is not storage throughput.

RC5 installs prod2 and retains the validated RC4 rescue1 binary and bootloader.
Use the RC4 tag for matching rescue1 source and config. Fresh-device
installation, first login, native BootROM SD boot and clean-source
reproduction of the full release are not yet validated. Pre-release only.
The build script takes FIRMWARE_DIR as its second argument and overrides
CONFIG_EXTRA_FIRMWARE_DIR. The supplied prod2.dtb is the tested DTB; it
can be derived by preprocessing usb3.dtso with kernel headers, compiling
with dtc -@ and applying it to sd1.dtb using fdtoverlay.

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

RC4 provides the SD installer image.
Direct BootROM SD boot remains unvalidated.

## Wi-Fi configuration

Install the updated installer/sd/a312-config with mode 0755.
Use mode 0644 for networkd configuration files containing no credentials.
Never embed private Wi-Fi profiles in public images.
See [Wi-Fi setup and validation](WIFI.md).
