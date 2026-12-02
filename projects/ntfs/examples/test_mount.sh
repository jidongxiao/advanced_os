#!/usr/bin/env bash
set -euo pipefail

MOD_NAME="myntfs_mount"
KO_FILE="${MOD_NAME}.ko"
IMG_FILE="test_ntfs.img"
MNT_DIR="mnt_test"

cleanup() {
    set +e
    mountpoint -q "$MNT_DIR" && sudo umount "$MNT_DIR"
    lsmod | grep -q "^${MOD_NAME}\b" && sudo rmmod "$MOD_NAME"
    rm -rf "$MNT_DIR" "$IMG_FILE"
}
trap cleanup EXIT

make

dd if=/dev/zero of="$IMG_FILE" bs=1M count=4 status=none
mkdir -p "$MNT_DIR"

sudo insmod "$KO_FILE"
sudo mount -t myntfs -o loop "$IMG_FILE" "$MNT_DIR"
sudo umount "$MNT_DIR"
sudo rmmod "$MOD_NAME"

echo "PASS: load, mount, umount, unload succeeded."
