# FPT Play Box A312 production kernel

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

Kernel: Linux 6.12.114-fpt-a312-prod2
Architecture: ARMv7
Base: 6bf33e9dead46a7a2dd0dac34e1c0c3b50c46ce7

This branch contains the full patched Linux kernel tree.

Build materials:

- kernel.config: production kernel configuration
- kernel.patch: historical prod1 patch; current full source includes prod2 changes
- prod1.dts: historical prod1 Device Tree; current prod2.dts is in kernel/boards/a312/
- a312_tsensor_probe.c: SoC temperature module
- build-info.txt: toolchain and firmware requirements

External firmware and build dependencies must be
provided separately.

Hardware: FPT Play Box A312 / Hi3798MV100.
