#!/bin/bash
set -Eeuo pipefail
export LC_ALL=C

R=$(cd "$(dirname "$0")/.." && pwd)

S="$R/kernel/linux"
B=$(realpath -m "${1:?Usage: build-kernel.sh OUT_DIR FIRMWARE_DIR}")
F=$(realpath "${2:?Missing firmware directory}")

test -d "$F"
test ! -e "$B"

case "$B/" in
    "$S/"*) echo OUT_DIR_MUST_BE_OUTSIDE_KERNEL; exit 1 ;;
esac

mkdir -p "$B"

cp "$S/a312-build/kernel.config" "$B/.config"

"$S/scripts/config" --file "$B/.config" \
    --set-str EXTRA_FIRMWARE_DIR "$F"

M=(
    make -C "$S"
    "O=$B"
    ARCH=arm
    LLVM=1
    LOCALVERSION=
)

"${M[@]}" olddefconfig
"${M[@]}" -j"${JOBS:-8}" zImage modules

REL=$("${M[@]}" -s kernelrelease)

test "$REL" = 6.12.114-fpt-a312-prod2

mkdir "$B/hwmon"

cp "$S/a312-build/a312_tsensor_probe.c" \
    "$S/a312-build/Makefile" \
    "$B/hwmon/"

"${M[@]}" M="$B/hwmon" modules

case "${A312_DTB:-prod2-hs25}" in
    prod2|prod2-hs25)
        DTB="$R/kernel/boards/a312/${A312_DTB:-prod2-hs25}.dtb"
        ;;
    *)
        echo INVALID_A312_DTB
        exit 2
        ;;
esac

test -s "$DTB"
DTB_NAME=$(basename "$DTB")

cat "$B/arch/arm/boot/zImage" "$DTB" \
    > "$B/zImage-dtb"

mkimage \
    -A arm -O linux -T kernel -C none \
    -a 0x02000000 -e 0x02000000 \
    -n 'A312 Linux candidate' \
    -d "$B/zImage-dtb" "$B/uImage-candidate"

python3 - "$B" <<'PY'
from pathlib import Path
import sys

b = Path(sys.argv[1])
p = (b / "uImage-candidate").read_bytes()
assert 64 < len(p) <= 16 * 1024 * 1024

p = p.ljust((len(p) + 511) // 512 * 512, b"\0")
(b / "kernel-candidate.bin").write_bytes(p)
PY

mkdir "$B/artifacts"

cp "$B/kernel-candidate.bin" \
    "$B/drivers/cpufreq/hi3798mv100-cpufreq.ko" \
    "$B/hwmon/a312_tsensor_probe.ko" \
    "$DTB" \
    "$B/artifacts/"

(
    cd "$B/artifacts"

    sha256sum \
        hi3798mv100-cpufreq.ko \
        a312_tsensor_probe.ko > SHA256SUMS

    sha256sum kernel-candidate.bin "$DTB_NAME" \
        > IMAGE-SHA256SUMS
)

echo "KERNEL_RELEASE=$REL"
echo "ARTIFACTS=$B/artifacts"
echo KERNEL_BUILD=PASS
echo HARDWARE_VALIDATION=REQUIRED
