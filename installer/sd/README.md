# FPT A312 SD Installer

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

Target: FPT Play Box A312, A311-M4 board, Hi3798MV100.

Validated hardware:
- 1 GiB RAM
- Toshiba 004G90 nominal 4 GB eMMC
- 7,733,248 user-area sectors
- 512-byte sectors
- SDIO0 microSD controller

Files:
- a312-install: offline verification and eMMC installer.
- a312-rescue-init: interactive installer entry point.
- rescue1.config: configuration used for the rescue kernel.

The SD1 device tree is located in kernel/boards/a312/.

The rescue kernel uses Linux 6.12.114-fpt-a312-rescue1
and mounts /dev/mmcblk1p1 as its root filesystem.

The MAJ:MIN root-device check uses raw findmnt output
to avoid whitespace-related comparison failures.

The production installer does not include the temporary
candidate auto-restoration helper used during testing.

Authentication:
- User-selected root password during installation.
- SSH password authentication enabled on installed Debian.
- Empty passwords prohibited.
- SSH public keys are optional, not required.
- No shared or preset root password in the public image.
- Unique SSH host keys generated on first boot.

Hardware validation:
- Assisted rescue boot: PASS.
- Offline payload verification: PASS.
- Temporary candidate restoration: PASS.
- Return to installed Debian: PASS.
- Native SD boot: not validated.
- Full installation using this SD installer: not validated.

Do not remove the storage geometry or integrity guards.


## First login configuration

- a312-config: interactive Debian configuration.
- 90-a312-first-login.sh: interactive root login hook.

The installer verifies these files before installation
and installs them into the target Debian filesystem.
