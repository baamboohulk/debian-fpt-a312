# FPT A312 SD-card installation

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

Status: assisted rescue boot validated on physical hardware.

The SD installer uses a Debian rescue environment with
an offline payload containing the bootloader, baseline
kernel, production candidate and clean Debian rootfs.

## Supported hardware

- FPT Play Box A312 / A311-M4.
- HiSilicon Hi3798MV100.
- 1 GiB RAM.
- Toshiba 004G90 nominal 4 GB eMMC.

The original FPT bootloader, Linux kernel and the eMMC
EXT_CSD register all report 3,776 MiB of user capacity.

EXT_CSD SEC_COUNT: 0x00760000 (7,733,248 sectors).

Other storage geometries have not been validated.

## SD support

See [SD1 hardware support](SD1.md).

Linux SD detection, SD reads, assisted rescue boot and
offline installer verification passed on physical hardware.

The rescue root filesystem is /dev/mmcblk1p1.
The installed Debian root filesystem is /dev/mmcblk0p15.

The rescue kernel was started using the existing eMMC
candidate mechanism. This does not establish direct
BootROM boot from an SD card.

## Installer source

See [installer source](../installer/sd/README.md).

The installer checks the board, storage geometry, mount
state, swap state and payload integrity before installation.

Installation mode requires explicit user confirmation and
a user-selected root password of at least 12 characters.
The password works for both the local console and SSH.
SSH public keys are optional and are not required.

Installation is destructive to the target system.
Do not execute installation mode from installed Debian.

## Release status

The SD installer image remains a release candidate.

A fresh-device bootstrap and the complete destructive
SD-to-eMMC installation path have not been validated.

RC4 is the current downloadable SD installer image.
The legacy RC1 release is retired.

Never use TV98 bootloader or kernel images on the A312.

## Starting the rescue kernel through TFTP

See [TFTP preparation and RAM loading](INSTALL-TFTP.md).

The original FPT Fastboot supported TFTP RAM loading during
earlier hardware tests. No new bootstrap binary is required
for the proposed TFTP workflow.

The exact rescue1 TFTP installation path still requires
end-to-end validation on a suitable target.


## First login

See [First login setup](FIRST-LOGIN.md).

The installed system includes the a312-config utility.
