# Minimal `myntfs` Mount Example

This directory contains a minimal Linux kernel module (`myntfs_mount.c`) demonstrating how to register a block-backed filesystem (`myntfs`) using the `fs_context` API and mount/unmount it on Linux 7.0.

## 1. Build the Kernel Module

```bash
make
```

This produces `myntfs_mount.ko`.

## 2. Load the Module

Insert the module into the running kernel and verify it is registered:

```bash
sudo insmod myntfs_mount.ko
grep myntfs /proc/filesystems
```

## 3. Mount the Disk Image

Because `myntfs` sets `FS_REQUIRES_DEV`, pass `-o loop` when mounting a raw disk image file (`.dd`) directly:

```bash
sudo mount -t myntfs -o loop ../ntfs-img-kw-1.dd /mnt
mount | grep myntfs
```

**Note**: This assumes the ntfs image ntfs-img-kw-1.dd is in the parent directory.

## 4. Unmount and Unload the Module

Unmount `/mnt` before removing the kernel module:

```bash
sudo umount /mnt
sudo rmmod myntfs_mount
```

To clean build artifacts:

```bash
make clean
```
