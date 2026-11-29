# A312 SD controller diagnostic

SD1 adds the f9820000 controller while retaining
the tested prod1 kernel binary and eMMC alias mmc0.

Configuration:
- SD alias mmc1
- 1-bit bus
- 12 MHz maximum frequency
- No 1.8 V switching

Hardware validation:
- SD controller binding
- SD card detection
- Two 8 MiB read-only reads with matching checksums
- Ethernet and hardware services active

The SD1 DTB is an optional diagnostic variant,
not the default production DTB.

BootROM SD boot, a bootable SD installer and SD
writes are not validated by this test.


## Build SD1

Use the SD-enabled Device Tree:

    A312_DTB=sd1 ./scripts/build-kernel.sh /tmp/a312-sd1 /path/to/firmware

The original prod1 DTB remains the default.

SD card read access is verified on physical hardware.
Native SD boot and the installation image are pending.
