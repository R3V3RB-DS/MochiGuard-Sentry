#!/usr/bin/env python3
"""Turns the fonts and icons into smooth 16-level pictures for the screen (src/type_data.h).

Usage: tools/make_type.py NUNITO_BOLD.ttf FREDOKA_SEMIBOLD.ttf LUCIDE.ttf LUCIDE_CODEPOINTS.json
They come from the npm packages @expo-google-fonts/nunito, @expo-google-fonts/fredoka and lucide-static.
Needs Pillow. Nunito and Fredoka: SIL Open Font License. Lucide: ISC License."""
import json, os, sys
from PIL import Image, ImageDraw, ImageFont

nunito, fredoka, lucide, points = sys.argv[1:5]
TEXT = [chr(c) for c in range(32, 127)] + ['\u2019', '\u2026', '\u00b7']
ICONS = ['shield-check', 'shield-alert', 'wifi', 'map-pin', 'cctv', 'bluetooth', 'router', 'cpu', 'credit-card', 'wrench', 'radar',
         'scan-search', 'graduation-cap', 'settings', 'scroll-text', 'bookmark', 'smartphone', 'ellipsis', 'x', 'download', 'rotate-cw',
         'lock-open', 'power', 'chevron-left', 'chevron-right', 'check', 'triangle-alert', 'crosshair', 'bell-off', 'info', 'trash-2',
         'key-round', 'star', 'trophy', 'house', 'lock', 'heart', 'gamepad-2', 'candy', 'hand', 'message-square',
         'utensils', 'shower-head', 'moon', 'syringe', 'shirt', 'dices', 'palette', 'paw-print', 'cat', 'sun', 'chevron-up', 'chevron-down', 'users', 'swords', 'music', 'calendar-check',
         'volume-2', 'volume-x', 'sparkles', 'timer', 'gift', 'flag', 'eye', 'bug', 'brick-wall', 'wand-sparkles', 'pencil', 'swatch-book', 'smile', 'thumbs-up']
FONTS = [('Body11', nunito, 12.5, 15), ('Body14', nunito, 14, 17), ('Body18', nunito, 18, 22), ('Body24', nunito, 23, 28),
         ('Head16', fredoka, 16, 19), ('Head21', fredoka, 21, 25), ('Head30', fredoka, 30, 35)]
out = ['// Made by tools/make_type.py. Do not edit.', '#pragma once', '#include "type.h"', 'namespace type {']
total = 0

def pack(chars, font, line, name, base=None):
    global total
    glyphs, data = [], bytearray()
    for ch in chars:
        box = font.getbbox(ch, anchor='ls')
        adv = round(font.getlength(ch))
        w, h = max(0, box[2] - box[0]), max(0, box[3] - box[1])
        if not w or not h: glyphs.append((len(data), 0, 0, 0, 0, adv)); continue
        im = Image.new('L', (w, h)); ImageDraw.Draw(im).text((-box[0], -box[1]), ch, font=font, fill=255, anchor='ls')
        # Keep each letter inside its own space, or the next one would paint over its edge.
        ink = [x for x in range(w) if max(im.crop((x, 0, x + 1, h)).tobytes()) > 70] or [0]
        im = im.crop((ink[0], 0, ink[-1] + 1, h)); w = im.size[0]
        x0 = max(0, box[0] + ink[0]); adv = max(adv, x0 + w)
        glyphs.append((len(data), w, h, x0, base + box[1], adv))
        px = [min(15, (v + 8) // 17) for v in im.tobytes()]
        if len(px) & 1: px.append(0)
        data += bytes(px[i] << 4 | px[i + 1] for i in range(0, len(px), 2))
    out.append('static const uint8_t k%sPx[] = {%s};' % (name, ','.join(map(str, data))))
    out.append('static const Glyph k%sGlyphs[] = {%s};' % (name, ','.join('{%d,%d,%d,%d,%d,%d}' % g for g in glyphs)))
    total += len(data) + len(glyphs) * 8

for name, path, size, line in FONTS:
    font = ImageFont.truetype(path, size)
    cap = -font.getbbox('H', anchor='ls')[1]
    base = round((line + cap) / 2) - 1
    pack(TEXT, font, line, name, base)
    out.append('const Font %s(k%sPx, k%sGlyphs, %d, %d);' % (name, name, name, line, base))
cp = json.load(open(points))
for size in (14, 20, 28, 40):
    font = ImageFont.truetype(lucide, size)
    glyphs, data = [], bytearray()
    for ic in ICONS:
        ch = chr(cp[ic])
        big = Image.new('L', (size * 4, size * 4)); f4 = ImageFont.truetype(lucide, size * 4)
        b = f4.getbbox(ch, anchor='ls'); w4 = f4.getlength(ch)
        ImageDraw.Draw(big).text(((size * 4 - w4) / 2, size * 4), ch, font=f4, fill=255, anchor='ls')
        bb = big.getbbox(); cx, cy = (bb[0] + bb[2]) // 2, (bb[1] + bb[3]) // 2
        im = Image.new('L', big.size); im.paste(big, (size * 2 - cx, size * 2 - cy)); im = im.resize((size, size), Image.BOX)
        glyphs.append((len(data), size, size, 0, 0, size))
        px = [min(15, (min(255, int(v * 1.15)) + 8) // 17) for v in im.tobytes()]
        data += bytes(px[i] << 4 | px[i + 1] for i in range(0, len(px), 2))
    out.append('static const uint8_t kIcon%dPx[] = {%s};' % (size, ','.join(map(str, data))))
    out.append('static const Glyph kIcon%dGlyphs[] = {%s};' % (size, ','.join('{%d,%d,%d,%d,%d,%d}' % g for g in glyphs)))
    total += len(data) + len(glyphs) * 8
out.append('}  // namespace type')
path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'type_data.h')
open(path, 'w').write('\n'.join(out) + '\n')
print(total, 'bytes')
