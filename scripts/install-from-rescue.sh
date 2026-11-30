#!/bin/bash
set -Eeuo pipefail

URL=${1:?Missing HTTP directory URL}
MANIFEST=${2:?Missing trusted manifest SHA256}

test "$(id -u)" = 0

for c in wget sha256sum gzip dd blockdev awk findmnt; do
    command -v "$c" >/dev/null
done


model=$(tr -d '\000' </proc/device-tree/model)

case "$model" in
    'FPT Play Box A312'*) ;;
    *) echo UNSUPPORTED_BOARD; exit 1 ;;
esac

B=/sys/class/block

test "$(cat "$B/mmcblk0/size")" = 7733248
test "$(cat "$B/mmcblk0p1/start")" = 0
test "$(cat "$B/mmcblk0p1/size")" = 2048
test "$(cat "$B/mmcblk0p13/start")" = 937984
test "$(cat "$B/mmcblk0p13/size")" = 696320
test "$(cat "$B/mmcblk0p15/start")" = 2699264
test "$(cat "$B/mmcblk0p15/size")" = 5033984

major=$(cut -d: -f1 "$B/mmcblk0/dev")

awk -v m="$major:" '
    index($3,m)==1 {bad=1}
    END {exit bad}
' /proc/self/mountinfo

test "$(wc -l </proc/swaps)" = 1

for p in mmcblk0 mmcblk0p1 mmcblk0p13 mmcblk0p15; do
    test -z "$(ls -A "$B/$p/holders")"
done

grep -q ' /run tmpfs ' /proc/mounts

T=$(mktemp -d /run/a312-install.XXXXXXXX)
trap 'rm -rf "$T"' EXIT

cd "$T"

for f in SHA256SUMS bootloader-padded.bin kernel-baseline.bin \
    kernel-candidate.bin rootfs.img.gz rootfs.raw.sha256
do
    wget -O "$f" "$URL/$f"
done

test "$(sha256sum SHA256SUMS | cut -d' ' -f1)" = "$MANIFEST"

sha256sum -c SHA256SUMS

printf '%s\n' \
    'e91b4c0172822f61d3e664dd7a24b315076e47eaa8624c5fe72fd0845bedbe6b  bootloader-padded.bin' \
    '8701e8a77b3596b7012f056d7b4f1824e38e6ac6800796a059e2305b1c783458  kernel-baseline.bin' \
    '25570c90021cf117f96dcef8a6fe3508a3dbf5864a3127015bf5736ff9914750  kernel-candidate.bin' |
    sha256sum -c -

test "$(gzip -dc rootfs.img.gz | wc -c)" = 2577399808

grep -Eq '^[0-9a-f]{64}$' rootfs.raw.sha256

test "$(gzip -dc rootfs.img.gz | sha256sum | cut -d' ' -f1)" =     "$(cat rootfs.raw.sha256)"

echo ROOTFS_PREWRITE_SHA256=PASS


for p in 1 13 15; do
    blockdev --flushbufs "/dev/mmcblk0p$p"
done

printf 'This erases the target Linux/Android data. Type INSTALL-A312-DEBIAN: '
read -r answer </dev/tty
test "$answer" = INSTALL-A312-DEBIAN

echo WRITING_ROOTFS

gzip -dc rootfs.img.gz |
    dd of=/dev/mmcblk0p15 bs=1M conv=fsync

blockdev --flushbufs /dev/mmcblk0p15

test "$(sha256sum /dev/mmcblk0p15 | cut -d' ' -f1)" = \
    "$(cat rootfs.raw.sha256)"

echo ROOTFS_READBACK=PASS

echo WRITING_KERNELS

dd if=/dev/zero of=/dev/mmcblk0p13 \
    bs=512 seek=32768 count=1 conv=notrunc,fsync

dd if=kernel-baseline.bin of=/dev/mmcblk0p13 \
    bs=512 conv=notrunc,fsync

dd if=kernel-candidate.bin of=/dev/mmcblk0p13 \
    bs=512 skip=1 seek=32769 conv=notrunc,fsync

dd if=kernel-candidate.bin of=/dev/mmcblk0p13 \
    bs=512 count=1 seek=32768 conv=notrunc,fsync

blockdev --flushbufs /dev/mmcblk0p13

test "$(dd if=/dev/mmcblk0p13 bs=512 count=10782 |
    sha256sum | cut -d' ' -f1)" = \
    "$(sha256sum kernel-baseline.bin | cut -d' ' -f1)"

test "$(dd if=/dev/mmcblk0p13 bs=512 skip=32768 count=10953 |
    sha256sum | cut -d' ' -f1)" = \
    "$(sha256sum kernel-candidate.bin | cut -d' ' -f1)"

echo KERNEL_READBACK=PASS

# Write the new bootloader only after rootfs and both kernels pass.

echo WRITING_BOOTLOADER

dd if=bootloader-padded.bin of=/dev/mmcblk0p1 \
    bs=512 count=473 conv=notrunc,fsync

blockdev --flushbufs /dev/mmcblk0p1

test "$(dd if=/dev/mmcblk0p1 bs=512 count=473 |
    sha256sum | cut -d' ' -f1)" = \
    "$(sha256sum bootloader-padded.bin | cut -d' ' -f1)"

sync

echo BOOTLOADER_READBACK=PASS
echo INSTALL_A312_DEBIAN=PASS
echo REBOOT=NOT_PERFORMED
