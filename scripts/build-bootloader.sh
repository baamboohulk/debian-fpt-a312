#!/bin/bash
set -Eeuo pipefail

R=$(cd "$(dirname "$0")/.." && pwd)

SDK=$(realpath "${1:?Usage: build-bootloader.sh DISPOSABLE_SDK_CHECKOUT production|recovery}")

mode=${2:-production}

ref=$(cat "$R/bootloader/SDK_COMMIT")

test "$(git -C "$SDK" rev-parse HEAD)" = "$ref"

test -z "$(git -C "$SDK" status --porcelain)"

case "$mode" in
    production)
        BOARD=0001-a312-production-board.patch
        ;;
    recovery)
        BOARD=recovery-baseline-board.patch
        ;;
    *)
        exit 2
        ;;
esac

patches=(
    "$R/bootloader/patches/$BOARD"
    "$R/bootloader/patches/0002-a312-mmc-read-guard.patch"
)

git -C "$SDK" apply --check "${patches[@]}"
git -C "$SDK" apply "${patches[@]}"

cd "$SDK/HiSTBLinuxV100R005C00SPC041B020"

CFG=configs/hi3798mv100/hi3798mdmo1d_hi3798mv100_cfg.mak

cmp "$CFG" "$R/bootloader/config/bootloader-board.cfg.mak"

TAG="a312-$mode-$(date +%Y%m%dT%H%M%S)"

bash -c '
    source ./env.sh &&
    make -j1 SDK_CFGFILE="$1" CFG_HI_OUT_DIR="$2" hiboot
' -- "$CFG" "$TAG"

B="out/hi3798mv100/$TAG/image/fastboot-burn.bin"

test -s "$B"

sha256sum "$B"

echo "BOOTLOADER_ARTIFACT=$PWD/$B"
echo BOOTLOADER_BUILD=PASS
echo HARDWARE_VALIDATION=REQUIRED
echo FLASH=NOT_PERFORMED
