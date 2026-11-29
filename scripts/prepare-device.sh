#!/bin/bash
set -Eeuo pipefail
umask 077

R=$(cd "$(dirname "$0")/.." && pwd)

KEY=${1:?Usage: prepare-device.sh public-key-file}

ssh-keygen -lf "$KEY"

test "$(wc -l < "$KEY")" = 1
grep -Eq '^ssh-ed25519 [A-Za-z0-9+/=]+([[:space:]].*)?$' "$KEY"

(cd "$R"; sha256sum -c RELEASE-SHA256SUMS)

O=$(mktemp -d "$HOME/a312-install.XXXXXXXX")
M=$(mktemp -d)

mounted=0

trap '
if [ "$mounted" = 1 ]; then
    sudo umount "$M" || exit 1
fi
rmdir "$M"
' EXIT

sudo -v </dev/tty

gzip -dc "$R/rootfs/rootfs.img.gz" > "$O/rootfs.img"

sudo tune2fs -U random "$O/rootfs.img"

sudo mount -o loop,nodev,nosuid,noexec "$O/rootfs.img" "$M"

mounted=1

sudo install -d -m 0700 "$M/root/.ssh"

awk '{print $1,$2}' "$KEY" |
    sudo tee "$M/root/.ssh/authorized_keys" >/dev/null

sudo chmod 0600 "$M/root/.ssh/authorized_keys"

printf 'Local console root password (Enter to keep locked): '
read -rs pw </dev/tty
echo

if [ -n "$pw" ]; then
    hash=$(printf '%s\n' "$pw" | openssl passwd -6 -stdin)
    sudo usermod -R "$M" -p "$hash" root
    unset hash
    sudo rm -f "$M/etc/shadow-"
fi
unset pw

MAC=$(python3 -c '
import secrets
print("02:"+":".join(f"{x:02x}" for x in secrets.token_bytes(5)))
')

sudo tee "$M/etc/systemd/network/10-a312.link" >/dev/null <<NET
[Match]
OriginalName=eth0

[Link]
MACAddressPolicy=none
MACAddress=$MAC
NET

sync

sudo umount "$M"
mounted=0

sudo e2fsck -fn "$O/rootfs.img"

sha256sum "$O/rootfs.img" | awk '{print $1}' \
    > "$O/rootfs.raw.sha256"

gzip -1n "$O/rootfs.img"

cp "$R/bootloader/bootloader-padded.bin" "$O/"
cp "$R/kernel/kernel-baseline.bin" "$O/"
cp "$R/kernel/kernel-candidate.bin" "$O/"

(
    cd "$O"
    sha256sum \
        bootloader-padded.bin \
        kernel-baseline.bin \
        kernel-candidate.bin \
        rootfs.img.gz \
        rootfs.raw.sha256 > SHA256SUMS

    sha256sum -c SHA256SUMS
    sha256sum SHA256SUMS
)

echo "DEVICE_INSTALL_DIRECTORY=$O"
echo "DEVICE_MAC=$MAC"
echo DEVICE_PROVISIONING=PASS
