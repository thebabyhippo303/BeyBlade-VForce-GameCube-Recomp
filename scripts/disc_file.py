#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 The Beyblade GC Template contributors.
"""Copy one file out of a GameCube disc image by its FST name (case-insensitive).

usage: disc_file.py DISC NAME OUT
The output belongs in the private work folder, never in this repository.
"""
import struct
import sys

disc, name, out = sys.argv[1:4]
with open(disc, 'rb') as f:
    header = f.read(0x440)
    fst_offset, fst_size = struct.unpack('>II', header[0x424:0x42C])
    f.seek(fst_offset)
    fst = f.read(fst_size)
    count = struct.unpack('>I', fst[8:12])[0]
    strings = fst[count * 12:]
    for i in range(1, count):
        word, offset, length = struct.unpack('>III', fst[i * 12:i * 12 + 12])
        if word >> 24:
            continue  # directory
        start = word & 0xFFFFFF
        end = strings.find(b'\0', start)
        if strings[start:end].decode('latin1').lower() == name.lower():
            f.seek(offset)
            with open(out, 'wb') as o:
                o.write(f.read(length))
            break
    else:
        sys.exit('disc_file: ' + name + ' is not on the disc')
