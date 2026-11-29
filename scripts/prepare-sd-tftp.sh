#!/bin/bash
set -Eeuo pipefail

export LC_ALL=C

SRC=${1:?Usage: prepare-sd-tftp.sh KERNEL_RESCUE_BIN TFTP_DIRECTORY}
OUT=${2:?Missing TFTP directory}

test -f "$SRC"
test -d "$OUT"
test ! -e "$OUT/a312-rescue.uImage"
test ! -L "$OUT/a312-rescue.uImage"

python3 - "$SRC" "$OUT" <<'PY'
from pathlib import Path
import hashlib
import struct
import sys
import zlib

src, out = map(Path, sys.argv[1:])

raw = src.read_bytes()

expected = (
    "2faf8b3c8ae37c07e4d97e7607259c6c153d9f6831cd99dbcd477bd24dd26186"
)

def require(ok, name):
    if not ok:
        raise SystemExit(name + "=FAIL")
    print(name + "=PASS")

require(
    hashlib.sha256(raw).hexdigest() == expected,
    "RESCUE_BINARY_SHA256"
)

require(
    len(raw) == 10827 * 512,
    "RESCUE_BINARY_SIZE"
)

header = raw[:64]

(
    magic, hcrc, timestamp, size,
    load, entry, dcrc,
    os_id, arch, image_type, comp, name
) = struct.unpack(">7I4B32s", header)

require(magic == 0x27051956, "UIMAGE_MAGIC")

check = header[:4] + b"\0"*4 + header[8:]

require(
    zlib.crc32(check) == hcrc,
    "UIMAGE_HEADER_CRC"
)

end = 64 + size

require(
    64 < end <= len(raw),
    "UIMAGE_PAYLOAD_SIZE"
)

require(
    len(raw) - end < 512 and not any(raw[end:]),
    "UIMAGE_PADDING"
)

require(
    zlib.crc32(raw[64:end]) == dcrc,
    "UIMAGE_DATA_CRC"
)

require(
    (os_id, arch, image_type, comp) == (5, 2, 2, 0),
    "UIMAGE_ARM_LINUX_FORMAT"
)

require(
    load == 0x02000000 and entry == 0x02000000,
    "UIMAGE_LOAD_ENTRY"
)

image = raw[:end]

dst = out / "a312-rescue.uImage"

with dst.open("xb") as f:
    f.write(image)

dst.chmod(0o644)

require(dst.read_bytes() == image, "UIMAGE_READBACK")

print("UIMAGE_SHA256=" + hashlib.sha256(image).hexdigest())
print("TFTP_IMAGE=" + str(dst))
print("TFTP_BYTES=" + str(len(image)))
print(f"TFTP_CRC32={zlib.crc32(image):08x}")

print()
print("=== FASTBOOT COMMANDS ===")
print("tftp 0x10000000 a312-rescue.uImage")
print(f"crc32 0x10000000 0x{len(image):x}")
print()
print("Only boot after transfer size and CRC32 match:")
print("bootm 0x10000000")

print("TFTP_PREPARATION=PASS")
PY
