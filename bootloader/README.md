# A312 bootloader

The patches in this directory target the pinned HiSilicon
SDK commit.

Production:
- A312 board initialization and candidate kernel selection
- Kernel CRC validation and baseline fallback
- eMMC read guard

Recovery:
- Baseline-only Linux loader
- The same eMMC read guard

See docs/BUILD.md for build instructions.

CRC is not cryptographic authentication.
Automatic rollback after a hanging kernel is not implemented.
