#!/usr/bin/env python3
"""Makes web/fonts.css: only the letters and icons that the web page uses, packed into the page itself.

Needs fonttools and brotli. Usage: tools/make_webfont.py NUNITO.ttf FREDOKA.ttf LUCIDE.ttf CODEPOINTS.json
"""
import base64
import io
import json
import os
import sys

from fontTools import subset
from fontTools.ttLib import TTFont

ICONS = {"bell": "a", "scan-search": "b", "list-checks": "c", "star": "d", "scroll-text": "e", "settings": "f", "shield-check": "g", "shield-alert": "h",
         "check": "i", "lock": "j", "wifi": "k", "bluetooth": "l", "map-pin": "m", "camera": "n", "router": "o", "graduation-cap": "p", "sparkles": "q", "x": "r"}


def pack(path, chars, rename=None):
    font = TTFont(path)
    if rename:
        for t in ('GSUB', 'GPOS', 'GDEF'):
            if t in font:
                del font[t]
    o = subset.Options()
    o.flavor = "woff2"
    o.hinting = False
    o.layout_features = ["kern"] if rename is None else []
    o.name_IDs = []
    o.notdef_outline = False
    s = subset.Subsetter(o)
    s.populate(unicodes=chars)
    s.subset(font)
    if rename:
        for t in font["cmap"].tables:
            t.cmap = {rename[c]: g for c, g in t.cmap.items() if c in rename}
    font.flavor = "woff2"
    b = io.BytesIO()
    font.save(b)
    return base64.b64encode(b.getvalue()).decode()


nunito, fredoka, lucide, points = sys.argv[1:5]
latin = list(range(32, 127)) + [0x2019, 0x201C, 0x201D, 0x2026, 0xB7, 0xA9, 0xE9]
codes = json.load(open(points))
rename = {codes[n]: ord(c) for n, c in ICONS.items()}
faces = [("Nunito", pack(nunito, latin)), ("Fredoka", pack(fredoka, latin)), ("Icons", pack(lucide, list(rename), rename))]
out = "".join('@font-face{font-family:%s;src:url(data:font/woff2;base64,%s)}\n' % f for f in faces)
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "web", "fonts.css"), "w") as f:
    f.write(out)
print({n: len(d) for n, d in faces}, "icons:", ICONS)
