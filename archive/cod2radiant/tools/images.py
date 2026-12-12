#!/usr/bin/env python3
"""Copy the bitmaps, icons and cursors out of your own retail exe: images.py retail.exe outdir"""
import pathlib
import struct
import sys

import pefile

pe = pefile.PE(sys.argv[1])
res = pathlib.Path(sys.argv[2])
res.mkdir(parents=True, exist_ok=True)
items = []
for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
    for e in t.directory.entries:
        for l in e.directory.entries:
            items.append((pefile.RESOURCE_TYPE.get(t.id), str(e.name if e.name is not None else e.id),
                          pe.get_data(l.data.struct.OffsetToData, l.data.struct.Size)))
icons = {n: d for t, n, d in items if t == "RT_ICON"}
cursors = {n: d for t, n, d in items if t == "RT_CURSOR"}
for t, n, d in items:
    if t == "RT_BITMAP":
        # a .bmp file is the BITMAPINFO+bits resource with a 14-byte file header in front
        hsz, = struct.unpack_from("<I", d, 0)
        bits, clr = struct.unpack_from("<HI", d, 14)[0], struct.unpack_from("<I", d, 32)[0]
        pal = (clr or (1 << bits if bits <= 8 else 0)) * 4
        hdr = b"BM" + struct.pack("<IHHI", 14 + len(d), 0, 0, 14 + hsz + pal)
        (res / ("bitmap_%s.bmp" % n)).write_bytes(hdr + d)
    elif t == "RT_GROUP_ICON":
        _, _, cnt = struct.unpack_from("<HHH", d, 0)
        ents, blobs, off = [], [], 6 + 16 * cnt
        for i in range(cnt):
            w, h, colors, r, planes, bpp, size, iid = struct.unpack_from("<BBBBHHIH", d, 6 + 14 * i)
            blob = icons[str(iid)]
            ents.append(struct.pack("<BBBBHHII", w, h, colors, r, planes, bpp, len(blob), off))
            blobs.append(blob)
            off += len(blob)
        (res / ("icon_%s.ico" % n)).write_bytes(struct.pack("<HHH", 0, 1, cnt) + b"".join(ents) + b"".join(blobs))
    elif t == "RT_GROUP_CURSOR":
        _, _, cnt = struct.unpack_from("<HHH", d, 0)
        ents, blobs, off = [], [], 6 + 16 * cnt
        for i in range(cnt):
            w, h, planes, bpp, size, cid = struct.unpack_from("<HHHHIH", d, 6 + 14 * i)
            cur = cursors[str(cid)]
            hx, hy = struct.unpack_from("<HH", cur, 0)
            blob = cur[4:]
            ents.append(struct.pack("<BBBBHHII", w & 0xFF, (h // 2) & 0xFF, 0, 0, hx, hy, len(blob), off))
            blobs.append(blob)
            off += len(blob)
        (res / ("cursor_%s.cur" % n)).write_bytes(struct.pack("<HHH", 0, 2, cnt) + b"".join(ents) + b"".join(blobs))
