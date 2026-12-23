#!/usr/bin/env python3
"""Draws the stat screen style backdrops (240x160, 15 colours) and their palettes.

Run from anywhere: it writes Gfx/*.png (tiles for Png2Dmp) and Source/StatStyleData.h (palettes).
Palette index 0 is transparent on a BG, so no pixel uses it.
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
GOLD = (240, 224, 160)
EDGE = (216, 200, 128)
# the colour wedge: blue, red and green units, then everyone else
FACTIONS = [(40, 88, 160), (176, 48, 56), (32, 128, 104), (112, 64, 144)]


def rgb15(c):
    return (c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10)


def mix(a, b, t):
    return tuple(int(a[i] * (1 - t) + b[i] * t) for i in range(3))


def slash(half=False):
    """Style E: a colour wedge behind the portrait, cut by a gold diagonal, and a diamond crest under the
    line. Returns indices and one palette per faction."""
    S = 4
    labels = Image.new("L", (240 * S, 160 * S), 0)
    d = ImageDraw.Draw(labels)

    # an ordinary portrait's wedge ends at y 80; a halfbody's art is 128 lines tall and wider
    top, bottom = (114, 128) if half else (98, 80)

    def edge(y, o):
        return ((top - y / 8 + o) * S, y * S)

    d.polygon([(0, 0), edge(0, 0), edge(bottom, 0), (0, bottom * S)], fill=1)
    d.polygon([edge(0, 0), edge(0, 5), edge(bottom, 5), edge(bottom, 0)], fill=2)
    d.rectangle((0, bottom * S, int(top - bottom / 8 + 5) * S - 1, (bottom + 1) * S - 1), fill=2)
    if not half:
        # the crest, whole, in the middle of the name panel: rings from the outside in
        cx, cy = 46 * S, 120 * S
        for r, label in ((38, 3), (32, 4), (22, 3), (18, 4), (7, 3)):
            d.polygon([(cx, cy - r * S), (cx + r * S, cy), (cx, cy + r * S), (cx - r * S, cy)], fill=label)
    keys = []
    out = Image.new("P", (240, 160))
    px = labels.load()
    for y in range(160):
        band = min(y * 3 // 160, 2)  # the dark side fades in three steps
        for x in range(240):
            n = [0] * 5
            for j in range(S):
                for i in range(S):
                    n[px[x * S + i, y * S + j]] += 1
            # edges are softened with one half step: the two labels that cover most of the pixel
            a, b = sorted(range(5), key=lambda i: -n[i])[:2]
            if n[b] * 4 < n[a] + n[b]:
                b = a
            elif n[a] * 4 < (n[a] + n[b]) * 3:
                a, b = sorted((a, b))
            else:
                b = a
            pair = tuple(sorted((a, b)))
            # the crest's soft edge always mixes with the middle step, to stay within 15 colours
            crest = max(pair) > 2
            key = (pair, 1 if crest and 0 in pair else band if 0 in pair else 0)
            if key not in keys:
                keys.append(key)
            out.putpixel((x, y), keys.index(key) + 1)
    assert len(keys) <= 15, len(keys)

    pals = []
    dark = [(32, 40, 56), (24, 32, 48), (16, 16, 32)]
    for main in FACTIONS:
        pal = [(0, 0, 0)]
        shade = dark[2]
        crest = [mix(FACTIONS[0], shade, 0.6), mix(FACTIONS[0], shade, 0.8)]  # player blue for every army
        for pair, band in keys:
            cols = [dark[band], main, GOLD] + crest
            pal.append(mix(cols[pair[0]], cols[pair[1]], 0.5))
        pals.append(pal + [(0, 0, 0)] * (16 - len(pal)))
    return out, pals


def glass(half=False):
    """Style C: the chapel with a glass window behind the page and one behind the name plate."""
    base = Image.open(os.path.join(ROOT, "Contents/External/StatScreenfx/Gfx/Img_StatScreenBG.png"))
    im = base.convert("RGBA").crop((8, 0, 248, 160))
    if half:
        # one arch repeated: the halfbody's backdrop shares VRAM with its art, so it has to repeat its tiles
        arch = im.crop((16, 0, 64, 160))
        for x in range(0, 240, 48):
            im.paste(arch, (x, 0))
    for box in (((120, 0, 239, 159), (0, 128, 118, 159)) if half else ((96, 0, 239, 159), (1, 80, 94, 159))):
        w = Image.new("RGBA", (240, 160))
        ImageDraw.Draw(w).rounded_rectangle(box, 3, fill=(24, 32, 72, 208), outline=EDGE + (255,))
        im.alpha_composite(w)
    q = im.convert("RGB").quantize(15, dither=Image.Dither.NONE)
    pal = q.getpalette()[:45]
    cols = [(0, 0, 0)] + [tuple(pal[i:i + 3]) for i in range(0, len(pal), 3)]
    cols += [(0, 0, 0)] * (16 - len(cols))
    q.putdata([p + 1 for p in q.getdata()])
    return q, [cols]


def dedupe(img):
    """The image's distinct 8x8 tiles, 30 to a row, and the 30x20 map of them."""
    tiles, index, tilemap = [], {}, []
    for y in range(20):
        for x in range(30):
            tile = img.crop((x * 8, y * 8, x * 8 + 8, y * 8 + 8))
            key = tile.tobytes()
            if key not in index:
                index[key] = len(tiles)
                tiles.append(tile)
            tilemap.append(index[key])
    assert len(tiles) <= 384, len(tiles)  # 0x6000D000 to the end of BG VRAM

    sheet = Image.new("P", (240, (len(tiles) + 29) // 30 * 8), 1)
    for i, tile in enumerate(tiles):
        sheet.paste(tile, (i % 30 * 8, i // 30 * 8))
    return sheet, tilemap


def save(name, img, pal):
    flat = [v for c in pal for v in c]
    img.putpalette(flat)
    img.save(os.path.join(HERE, "Gfx", name + ".png"), bits=4)


def main():
    lines = ["#pragma once", "", "/* Generated by ../gen.py */"]
    for name, (img, pals) in (("Slash", slash()), ("Glass", glass()),
                             ("SlashHalf", slash(True)), ("GlassHalf", glass(True))):
        if name.endswith("Half"):
            img, tilemap = dedupe(img)
            lines.append("")
            lines.append("static const u16 sStatStyleMap_%s[600] = {" % name)
            for i in range(0, 600, 15):
                lines.append("\t" + ", ".join(str(t) for t in tilemap[i:i + 15]) + ",")
            lines.append("};")
        save(name, img, pals[0])
        lines.append("")
        lines.append("static const u16 sStatStylePal_%s[%d][16] = {" % (name, len(pals)))
        for pal in pals:
            words = ["0x%04X" % rgb15(c) for c in pal]
            lines.append("\t{")
            lines.append("\t\t" + ", ".join(words[:8]) + ",")
            lines.append("\t\t" + ", ".join(words[8:]) + ",")
            lines.append("\t},")
        lines.append("};")
    with open(os.path.join(HERE, "Source", "StatStyleData.h"), "w") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
