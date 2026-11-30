# Starting the A312 SD installer using TFTP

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

## Validation status

The original FPT Fastboot successfully loaded an earlier
custom Linux kernel through TFTP on physical A312 hardware.

The current rescue kernel has been validated using the
eMMC-assisted boot path.

The combination of the original FPT Fastboot, this exact
rescue kernel and a complete SD-to-eMMC installation has
not yet been validated end to end.

This document describes the proposed installation path,
not a completed factory-installation certification.

## Requirements

- FPT A312 / A311-M4 with the validated 4 GB eMMC geometry.
- SD card containing the A312 SD installer image.
- A Linux computer and Ethernet connection.
- A compatible 3.3V TTL UART adapter.
- Python 3 and a TFTP server, such as tftp-hpa.

Use only your own device or one you are authorized to modify.
Do not connect the UART adapter's VCC pin.

## Prepare the rescue kernel

Verify the downloaded image against SHA256SUMS before use.

Write the decompressed SD image using an appropriate
disk-image writer. Verify the selected removable device
carefully because image writing erases its contents.

Mount the SD filesystem read-only on the computer.

The padded rescue kernel is located at:

    /a312/kernel-rescue.bin

From the source repository, run:

    TFTP_DIR=$(mktemp -d /tmp/a312-tftp.XXXXXXXX)
    chmod 755 "$TFTP_DIR"

    ./scripts/prepare-sd-tftp.sh \
        /path/to/mounted-sd/a312/kernel-rescue.bin \
        "$TFTP_DIR"

The tool verifies the exact kernel binary and generates
the transfer size, CRC32 and Fastboot commands.

Unmount the SD card before moving it to the A312.

## TFTP server

Select the computer's actual LAN address and start a
read-only TFTP server serving the prepared directory.

Example for tftp-hpa:

    sudo in.tftpd --foreground --listen \
        --address 192.168.2.8:69 \
        --secure "$TFTP_DIR"

Replace the example address with the actual computer IP.
Use a trusted local network. Do not expose TFTP to the Internet.

## Original FPT Fastboot

Insert the SD card while the A312 is powered off.

Connect UART at 115200 baud, 8N1, with no flow control.

Interrupt the original autoboot to enter its Fastboot
command prompt.

Example network configuration:

    setenv ipaddr 192.168.2.6
    setenv serverip 192.168.2.8
    setenv netmask 255.255.255.0
    ping 192.168.2.8

Use distinct, unused addresses appropriate for your LAN.

Run the TFTP and CRC32 commands printed by the preparation
tool. Do not proceed unless the transfer size and CRC32 match.

Only then use the generated bootm command.

Do not use saveenv, OTP commands or raw flash commands
during this RAM-loading step.

## Rescue installer

The rescue kernel is expected to mount /dev/mmcblk1p1
and start the SD installer.

First select the verification-only option.

Installation mode overwrites the target system and
requires explicit confirmation.

Do not use installation mode on an existing working
Debian installation unless you intend to reinstall it.

Never interrupt power during installation.

The installer writes the bootloader after the rootfs and
kernel readbacks have passed.

## First login and SSH

During installation, create and confirm your own root
password of at least 12 characters.

The installer enables root password authentication on the
installed Debian system after setting that password.

No SSH public key is required.

Find the device IP address from your router or local console:

    ip -4 addr show eth0

Connect from a computer:

    ssh root@DEVICE_IP

Enter the root password created during installation.

To change the password later, run:

    passwd

SSH public-key authentication remains optional for advanced users.

The device generates its own SSH host keys automatically.
Verify the host-key fingerprint on the first connection.

Empty passwords are not permitted. The distributed image
does not contain a shared root password.

Use a strong unique password and do not expose root SSH
directly to the public Internet.

## Limitations

- Direct BootROM SD boot is not established.
- Full installation through the current SD installer
  remains unvalidated on a fresh target.
- Only the tested 4 GB storage layout is supported.
- The TFTP preparation tool is pinned to the rescue1 binary.


## First login configuration menu

See [First login setup](FIRST-LOGIN.md).
