# Debian FPT Play Box A312 — v1.0.0-rc1

## Hardware

- FPT Play Box A312 / A311-M4
- HiSilicon Hi3798MV100
- ARMv7 Cortex-A7 quad-core
- 1 GB RAM / 4 GB eMMC
- Debian 12 ARMHF
- Linux 6.12.114-fpt-a312-prod1

## Verified

- Native eMMC boot and warm reboot
- Four CPU cores and high-resolution timers
- CPUFreq, default 600 MHz
- Ethernet 100 Mbps full duplex
- Strict kernel/module RWX
- SoC temperature monitoring
- ZRAM 256 MiB LZ4
- Hardware watchdog and automatic recovery
- Hardware service autostart
- Ten-minute stability test

## Release limitations

- Wi-Fi scan and WPA2 authentication passed.
- Wi-Fi DHCP and data transfer remain unverified.
- External USB storage remains unverified.
- No working hardware RTC established.
- Temperature readings are uncalibrated.
- Automatic thermal cooling is not implemented.
- 24-hour endurance test skipped.
- No automatic rollback of a hanging candidate kernel.
- Fresh-device installation has not been validated.
- A compatible RAM rescue environment is required.
- Third-party binary redistribution and corresponding
  source requirements remain under review.

Not compatible with TV98 H313/H616.
