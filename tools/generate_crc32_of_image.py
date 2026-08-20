#!/usr/bin/env python
# -*- coding: utf-8 -*-
from __future__ import print_function

import os
import sys
import zlib


def main():
    if len(sys.argv) < 2:
        print("Usage: {} <compressed binary file>".format(sys.argv[0]))
        return 2

    source_image = sys.argv[1]
    prefix = b"CRC32_OF_IMAGE=0x"

    image_size = os.path.getsize(source_image)
    print("Size of the image", source_image, "is", image_size)
    if image_size < 4096:
        print("Wrong image file!")
        return 1

    with open(source_image, "rb") as f:
        f.seek(image_size - 4096, 0)
        last_4k = f.read(4096)

    crc_loc = last_4k.find(prefix)
    if crc_loc < 0:
        print("The image format doesn't support the CRC32 check on the whole image")
        return 0

    print("location of the crc32 is", crc_loc)
    crc_offset = (image_size - 4096) + crc_loc + len(prefix)

    with open(source_image, "rb") as fi:
        head = fi.read(crc_offset)
        fi.read(8)  # skip old CRC32 ASCII
        tail = fi.read()

    print("bytes to generate crc32", len(head))

    generated_crc32 = zlib.crc32(head) & 0xFFFFFFFF

    dst = source_image + ".converted.bin"
    with open(dst, "wb") as fo:
        fo.write(head)
        fo.write("{:08X}".format(generated_crc32).encode("ascii"))
        fo.write(tail)

    print("Generate CRC is", hex(generated_crc32))
    return 0


if __name__ == "__main__":
    sys.exit(main())