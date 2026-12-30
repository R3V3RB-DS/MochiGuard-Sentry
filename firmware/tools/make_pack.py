#!/usr/bin/env python3
"""Packs the drawn frames into sentry.pak, the one file that goes on the memory card.

  make_pack.py FRAMES OUT.pak      FRAMES comes from art/yoru/pack.js. src/pak.h describes the file.
"""
import json, struct, sys, zlib
from pathlib import Path
import numpy as np
from PIL import Image

W, H, SECTOR, BENCH = 240, 252, 512, 262144


def rle(row):
    """0-127: that many plus one pixels follow. 128-255: the next pixel, 3 to 130 times."""
    out, lit, i, n = bytearray(), bytearray(), 0, len(row)
    def flush():
        for k in range(0, len(lit), 128):
            part = lit[k:k + 128]
            out.append(len(part) - 1); out.extend(part)
        lit.clear()
    while i < n:
        k = i + 1
        while k < n and row[k] == row[i] and k - i < 130: k += 1
        if k - i >= 3:
            flush(); out.append(k - i + 125); out.append(row[i]); i = k
        else:
            lit.append(row[i]); i += 1
    flush()
    return out


def encode(new, old):
    """Boxes that changed, each up to 8 rows high."""
    out = bytearray()
    diff = np.ones((H, W), bool) if old is None else new != old
    for y in range(0, H, 8):
        band = diff[y:y + 8]
        cols = np.flatnonzero(band.any(0))
        if not len(cols): continue
        cuts = np.flatnonzero(np.diff(cols) > 10)
        for part in np.split(cols, cuts + 1):
            x0, x1 = int(part[0]), int(part[-1])
            rows = np.flatnonzero(band[:, x0:x1 + 1].any(1))
            y0, y1 = int(rows[0]), int(rows[-1])
            out += bytes([x0, y + y0, x1 - x0, y1 - y0]) + rle(new[y + y0:y + y1 + 1, x0:x1 + 1].tobytes())
    return out


src, dst = Path(sys.argv[1]), Path(sys.argv[2])
clips = json.loads((src / "clips.json").read_text())
body, table, base = bytearray(), [], SECTOR * 8
def align():
    body.extend(b"\0" * (-len(body) % SECTOR))
for c in clips:
    pics = [np.asarray(Image.open(src / f"{c['id']}_{i:03d}.png").convert("RGB")) for i in range(c["frames"])]
    # One palette for the whole clip, from colours as the screen can show them.
    five = [np.stack([p[..., 0] >> 3, p[..., 1] >> 2, p[..., 2] >> 3], -1).astype(np.uint16) for p in pics]
    codes = [(f[..., 0] << 11 | f[..., 1] << 5 | f[..., 2]) for f in five]
    count = np.zeros(65536, np.int64)
    for q in codes: count += np.bincount(q.ravel(), minlength=65536)
    used = np.flatnonzero(count)
    rgb = np.stack([(used >> 11) * 255 / 31, (used >> 5 & 63) * 255 / 63, (used & 31) * 255 / 31], -1)
    if len(used) > 256:
        # Start from the commonest, then always the one worst served, and settle.
        w = np.sqrt(count[used]); pal = [int(np.argmax(w))]; near = ((rgb - rgb[pal[0]]) ** 2).sum(1)
        while len(pal) < 256:
            k = int(np.argmax(near * w)); pal.append(k); near = np.minimum(near, ((rgb - rgb[k]) ** 2).sum(1))
        cen = rgb[pal].copy()
        for _ in range(12):
            to = np.argmin(((rgb[:, None] - cen[None]) ** 2).sum(2), 1)
            for k in range(256):
                m = to == k
                if m.any(): cen[k] = np.average(rgb[m], axis=0, weights=w[m] ** 2)
        to = np.argmin(((rgb[:, None] - cen[None]) ** 2).sum(2), 1)
    else:
        cen, to = rgb, np.arange(len(used))
    lut = np.zeros(65536, np.uint8); lut[used] = to
    idx = [lut[q] for q in codes]
    p565 = [(round(r * 31 / 255) << 11 | round(g * 63 / 255) << 5 | round(b * 31 / 255)) for r, g, b in cen]
    p565 += [0] * (256 - len(p565))
    align(); pal_at = base + len(body)
    body += struct.pack(">256H", *p565)  # the screen wants the high byte first
    idx_at = base + len(body)
    n = len(idx); index_len = (n + 1) * 8
    body += b"\0" * index_len
    entries = []
    for i in range(n + 1):  # a whole picture, then what changes, and last what changes from the end back to the start
        d = encode(idx[i % n], idx[i - 1] if i else None)
        align(); entries.append((base + len(body), len(d))); body += d
    at = idx_at - base
    body[at:at + index_len] = b"".join(struct.pack("<II", *e) for e in entries)
    align()
    table.append(struct.pack("<28sHHII24x", c["name"].encode()[:27], n, c["fps"], pal_at, idx_at))
    size = sum(e[1] for e in entries[1:])
    print(f"{c['name']:22} {n:3} pictures, first {entries[0][1] // 1024} KB, then {size / n / 1024 * c['fps']:.0f} KB a second, most {max(e[1] for e in entries[1:]) / 1024:.0f} KB")
align()
assert len(table) < 60 and len(body) > BENCH
head = struct.pack("<8sHHHHIIII", b"SNTRYPAK", 1, len(table), W, H, base + len(body), base, BENCH, zlib.crc32(bytes(body[:BENCH])))
head = head.ljust(64, b"\0") + b"".join(table)
dst.write_bytes(head.ljust(base, b"\0") + body)
print(f"{dst.stat().st_size / 1e6:.1f} MB")
