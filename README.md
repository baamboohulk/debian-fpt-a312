# Debian for FPT Play Box A312

## Current main branch: microSD HS25

The default build now selects `prod2-hs25.dtb`, with 4-bit SD High Speed,
a 25 MHz clock limit and 3.3 V signaling. See [microSD validation](docs/MICROSD.md).
The existing RC5 installer image, rescue DTB and checksums are unchanged.
This is a source update, not a new installer release.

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

![Version](https://img.shields.io/badge/version-v1.0.0--rc4-blue)
![Debian](https://img.shields.io/badge/Debian-12-A80030)
![Architecture](https://img.shields.io/badge/architecture-ARMv7-green)
![Kernel](https://img.shields.io/badge/kernel-6.12.114-orange)

Convert an old FPT Play Box A312 into a lightweight
Debian Linux mini server.

## Hardware

| Component | Specification |
|---|---|
| Device | FPT Play Box A312 |
| Board | A311-M4 |
| SoC | HiSilicon Hi3798MV100 |
| CPU | Quad-core ARM Cortex-A7 |
| RAM | 1 GB |
| Storage | 4 GB eMMC |
| OS | Debian 12 ARMHF |
| Kernel | Linux 6.12.114-fpt-a312-prod1 |
| Ethernet | 100 Mbps |
| Wi-Fi | Realtek RTL8188EU |

## Features verified on real hardware

- Standalone Linux boot from internal eMMC
- No Android dependency
- Cold boot and warm reboot
- BootROM UART recovery
- Four CPU cores
- High-resolution timers
- CPU frequency control
- Strict kernel and module RWX
- Ethernet networking
- SoC temperature monitoring
- ZRAM 256 MiB with LZ4 compression
- Hardware watchdog with automatic recovery
- Automatic hardware service startup

## Resource usage

- Idle RAM usage: approximately 60 MiB
- Debian root filesystem usage: approximately 341 MiB
- Default CPU frequency: 600 MHz
- Watchdog timeout: 60 seconds

## Current limitations

- Wi-Fi WPA2 authentication passed.
- Wi-Fi DHCP and data transfer remain unverified.
- External USB storage remains unverified.
- Temperature sensor is not calibrated.
- Hardware RTC support is not established.
- 24-hour endurance testing was skipped.
- Automatic rollback after a valid kernel hangs is unavailable.
- Fresh-device installation and RAM rescue bootstrap
  are not yet validated as a complete installation kit.

## Downloads

- [Download SD installer image](https://github.com/baamboohulk/debian-fpt-a312/releases/download/v1.0.0-rc4/debian-fpt-a312-v1.0.0-rc4-sd.img.xz)
- [SHA256 checksums](https://github.com/baamboohulk/debian-fpt-a312/releases/download/v1.0.0-rc4/SHA256SUMS)
- [Release page](https://github.com/baamboohulk/debian-fpt-a312/releases/tag/v1.0.0-rc4)
- [Installation guide](docs/INSTALL-SD.md)
- [TFTP boot guide](docs/INSTALL-TFTP.md)
- [First login setup](docs/FIRST-LOGIN.md)

This is an experimental release candidate.
The scripts are not a validated one-click factory installer.

Installation can erase existing data and may require
UART recovery. Do not use on unrelated hardware.

Binary distribution remains subject to third-party
license and corresponding-source requirements.

## Source provenance

Linux:
https://github.com/duskbreakmist/hi3798-linux

Base commit:
6bf33e9dead46a7a2dd0dac34e1c0c3b50c46ce7

HiSilicon SDK:
https://github.com/glinuz/hi3798mv100

Base commit:
12aa0504880d518a9fa15800d4f7a305a1f94dc6

The kernel directory contains the current production
kernel patch, configuration and temperature module source.

## Contributions

Issues, hardware reports, patches and improvements
are welcome.

This is an independent community project and is not
an official FPT product.

## Full Linux kernel source

- [Browse full A312 production kernel source](https://github.com/baamboohulk/debian-fpt-a312/tree/main/kernel/linux)
- [Download full project source ZIP](https://github.com/baamboohulk/debian-fpt-a312/archive/refs/heads/main.zip)


## Development and installation

All source code and development changes are maintained on `main`.

- [Full Linux kernel](kernel/linux/)
- [Bootloader patches](bootloader/)
- [Debian hardware services](rootfs/)
- [Build instructions](docs/BUILD.md)
- [SD-card installer status](docs/INSTALL-SD.md)
- [Release downloads](https://github.com/baamboohulk/debian-fpt-a312/releases)

RC4 is the current SD installer release candidate. A directly bootable
SD-card installer has not yet been validated.


## SD installer login

The SD installer allows users to create their own root
password during installation.

Connect to installed Debian using:

    ssh root@DEVICE_IP

Use the password created during installation.
No SSH public key is required.

See [SD installation](docs/INSTALL-SD.md) and
[TFTP installation](docs/INSTALL-TFTP.md).




## First login setup

The SD installer lets users create their own root password
and log in using SSH password authentication.

The first interactive login opens a configuration menu.

Run `a312-config` to reopen the menu at any time.

- [First login configuration](docs/FIRST-LOGIN.md)
- [SD installation](docs/INSTALL-SD.md)
- [TFTP installation](docs/INSTALL-TFTP.md)
- [Download releases](https://github.com/baamboohulk/debian-fpt-a312/releases)

The SD installer is a release candidate. Direct BootROM
SD boot and the full fresh-device installation path
have not yet been validated.

## Wi-Fi

WPA2 authentication, DHCPv4 and gateway data transmission have passed hardware QA.
See [Wi-Fi setup and validation](docs/WIFI.md).
