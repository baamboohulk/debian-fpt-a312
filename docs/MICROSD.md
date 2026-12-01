# A312 microSD High Speed (25 MHz)

The production Device Tree uses a 4-bit bus, `max-frequency = <25000000>`,
`cap-sd-highspeed` and `no-1-8-v` for the controller at `mmc@f9820000`.
The 50 MHz configuration reproduced write transfer errors (EILSEQ), while
25 MHz passed runtime and native eMMC boot read/write tests. No driver,
DMA, pinmux or voltage changes were required.

## Hardware validation

On an A312 with a 4 GB SDHC card: native cold boot, card detection,
8 MiB direct read (11.6 MB/s), 64 MiB file write (5.1 MB/s), file readback
with SHA256 (7.5 MB/s), clean ext4 checks, and 128 MiB repeated read
with matching SHA256 before and after hotplug (7.5 MB/s) passed.
The write trace contained 102 successful write requests with no detected
transfer errors or resets. Hashing is included in the file readback and
128 MiB read timing. Results are specific to the tested board and card.

## Build and provenance

    A312_DTB=prod2-hs25 ./scripts/build-kernel.sh /tmp/a312-hs25 /path/to/firmware

The supplied `kernel/boards/a312/prod2-hs25.dtb` is the exact DTB used
in the hardware-tested candidate. To reproduce the Device Tree properties,
copy the historical `prod2.dtb`, then run the following on the copy:

    fdtput -t i prod2-hs25.dtb /soc/mmc@f9820000 bus-width 4
    fdtput -t i prod2-hs25.dtb /soc/mmc@f9820000 max-frequency 25000000
    fdtput -t i prod2-hs25.dtb /soc/mmc@f9820000 cap-sd-highspeed

The sorted DTS representation is equivalent to the tested DTB. Binary
identity of a complete clean-source kernel rebuild has not been verified.
The tested padded candidate SHA256 is
`76545ad11dc7a8aadb87166471fedddc4d7d43602401b7fa532d551a1e02a5af`.

## Release compatibility

The RC5 release and its pinned installer payload are unchanged. The
historical `prod2.dtb`, `sd1.dtb` and rescue binaries remain available.
Do not substitute a new candidate into the RC5 installer without updating
and validating its payload manifest and installer checks. Fresh-device
installation and direct BootROM SD boot remain unverified end to end.
Unmount the SD filesystem before removing the card.
