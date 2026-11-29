# Debian hardware overlay

This directory contains the source of the A312 services:

- CPUFreq policy and SoC temperature monitor
- ZRAM initialization
- Kernel-specific hardware watchdog management

The corresponding ARM modules are built separately.
Do not copy machine-specific SSH keys or credentials.

Service enablement and module checksums must match the
target kernel version.
