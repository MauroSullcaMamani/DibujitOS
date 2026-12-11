#!/bin/sh
set -eu
kernel=$1
output=$2
limine_files=$("$LIMINE" --print-datadir)
stage=$(mktemp -d "${TMPDIR:-/tmp}/dibujitos-iso.XXXXXX")
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/boot/limine" "$stage/EFI/BOOT"
cp "$kernel" "$stage/boot/kernel.elf"
cp "$limine_files"/limine-bios.sys "$limine_files"/limine-bios-cd.bin \
    "$limine_files"/limine-uefi-cd.bin "$stage/boot/limine/"
cp "$limine_files"/BOOTX64.EFI "$stage/EFI/BOOT/"
cp limine.conf "$stage/boot/limine/limine.conf"
"$XORRISO" -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image \
    --protective-msdos-label "$stage" -o "$output"
"$LIMINE" bios-install "$output"
