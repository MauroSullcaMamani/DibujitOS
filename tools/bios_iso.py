#!/usr/bin/env python3
"""Write a minimal ISO 9660 image with an El Torito BIOS boot entry."""
import argparse
import pathlib
import struct
import subprocess
import tempfile

SECTOR = 2048
BOOT = 22
KERNEL = BOOT + 1


def both(value, size):
    return value.to_bytes(size, "little") + value.to_bytes(size, "big")


def record(lba, length, name, directory=False):
    size = 33 + len(name) + (len(name) % 2 == 0)
    entry = bytearray(size)
    entry[0] = size
    entry[2:10] = both(lba, 4)
    entry[10:18] = both(length, 4)
    entry[18:25] = bytes([126, 12, 3, 0, 0, 0, 0])
    entry[25] = 2 if directory else 0
    entry[28:32] = both(1, 2)
    entry[32] = len(name)
    entry[33:33 + len(name)] = name
    return entry


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--nasm", required=True)
    parser.add_argument("boot")
    parser.add_argument("kernel", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    kernel = args.kernel.read_bytes()
    sectors = (len(kernel) + SECTOR - 1) // SECTOR
    if not 0 < sectors <= 208:
        parser.error("Kernel exceeds the BIOS bounce buffer")
    with tempfile.TemporaryDirectory() as work:
        boot = pathlib.Path(work) / "boot.bin"
        subprocess.run([args.nasm, "-f", "bin", f"-DLOAD_LBA={KERNEL}",
                        f"-DLOAD_SECTORS={sectors}", args.boot, "-o", boot], check=True)
        boot_image = boot.read_bytes()
    image = bytearray((KERNEL + sectors) * SECTOR)
    pvd = bytearray(SECTOR)
    pvd[:7] = b"\x01CD001\x01"
    pvd[8:40] = b"DIBUJITOS".ljust(32)
    pvd[40:72] = b"DIBUJITOS".ljust(32)
    pvd[80:88] = both(KERNEL + sectors, 4)
    pvd[120:124] = both(1, 2)
    pvd[124:128] = both(1, 2)
    pvd[128:132] = both(SECTOR, 2)
    pvd[132:140] = both(10, 4)
    struct.pack_into("<I", pvd, 140, 19)
    struct.pack_into(">I", pvd, 148, KERNEL + sectors)
    pvd[156:190] = record(20, SECTOR, b"\0", True)
    pvd[881] = 1
    image[16 * SECTOR:17 * SECTOR] = pvd
    off = 17 * SECTOR
    image[off:off + 7] = b"\0CD001\x01"
    image[off + 7:off + 39] = b"EL TORITO SPECIFICATION".ljust(32, b"\0")
    struct.pack_into("<I", image, off + 71, 21)
    image[18 * SECTOR:18 * SECTOR + 7] = b"\xffCD001\x01"
    struct.pack_into("<BBIHBB", image, 19 * SECTOR, 1, 0, 20, 1, 0, 0)
    off = 20 * SECTOR
    directory = (record(20, SECTOR, b"\0", True) + record(20, SECTOR, b"\1", True)
                 + record(KERNEL, len(kernel), b"KERNEL.BIN;1")
                 + record(BOOT, SECTOR, b"BOOT.BIN;1"))
    image[off:off + len(directory)] = directory
    off = 21 * SECTOR
    image[off] = 1
    image[off + 4:off + 28] = b"DibujitOS".ljust(24, b"\0")
    image[off + 30:off + 32] = b"\x55\xaa"
    checksum = -sum(struct.unpack_from("<16H", image, off)) & 0xffff
    struct.pack_into("<H", image, off + 28, checksum)
    struct.pack_into("<BBHBBHI", image, off + 32, 0x88, 0, 0, 0, 0, 4, BOOT)
    # Path tables are at sector boundaries; place the big-endian table at the
    # end of the image and update the volume length and pointer.
    image.extend(bytes(SECTOR))
    struct.pack_into(">BBIHBB", image, (KERNEL + sectors) * SECTOR, 1, 0, 20, 1, 0, 0)
    image[16 * SECTOR + 80:16 * SECTOR + 88] = both(KERNEL + sectors + 1, 4)
    image[BOOT * SECTOR:KERNEL * SECTOR] = boot_image
    image[KERNEL * SECTOR:KERNEL * SECTOR + len(kernel)] = kernel
    args.output.write_bytes(image)


if __name__ == "__main__":
    main()
