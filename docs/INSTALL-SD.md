# SD-card installation

Status: experimental / not yet validated.

The intended installation flow is:

1. Download the A312 SD installer image.
2. Write it to a removable SD card on a computer.
3. Boot the A312 into a rescue environment.
4. Validate the exact board and internal eMMC geometry.
5. Explicitly confirm installation to internal storage.
6. Shut down and remove the SD card.
7. Boot Debian independently from eMMC.

RC1 does not yet contain a bootable SD installer image.

Do not flash the existing eMMC payload directly to SD
and assume that the BootROM will boot it.

SD controller support, boot selection, RAM rescue and
fresh-device installation must be validated first.

Never use TV98 H313/H616 bootloader images on A312.

Linux SD detection and read-only access were validated
with the optional [SD1 DTB](SD1.md).

Native SD boot and installer validation remain pending.
