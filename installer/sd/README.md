# FPT A312 SD Installer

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
