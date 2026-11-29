# FPT Play Box A312 production kernel

Kernel: Linux 6.12.114-fpt-a312-prod1
Architecture: ARMv7
Base: 6bf33e9dead46a7a2dd0dac34e1c0c3b50c46ce7

This branch contains the full patched Linux kernel tree.

Build materials:

- kernel.config: production kernel configuration
- kernel.patch: A312 modifications
- prod1.dts: decompiled production Device Tree
- a312_tsensor_probe.c: SoC temperature module
- build-info.txt: toolchain and firmware requirements

External firmware and build dependencies must be
provided separately.

Hardware: FPT Play Box A312 / Hi3798MV100.
