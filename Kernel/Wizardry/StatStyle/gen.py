#!/usr/bin/env python3
"""Draws the stat screen style backdrops (240x160, 15 colours) and their palettes.

Run from anywhere: it writes Gfx/*.png (tiles for Png2Dmp) and Source/StatStyleData.h (palettes and, for the
halfbody backdrops, tile maps). Palette index 0 is transparent on a BG, so no pixel uses it.
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
GFX = os.path.join(ROOT, "Contents/External/StatScreenfx/Gfx")
GOLD = (240, 224, 160)
EDGE = (216, 200, 128)
GLASS = (24, 32, 72)
# blue, red and green units, then everyone else
FACTIONS = [(40, 88, 160), (176, 48, 56), (32, 128, 104), (112, 64, 144)]


def rgb15(c):
    return (c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10)


def mix(a, b, t):
    return tuple(int(a[i] * (1 - t) + b[i] * t) for i in range(3))


def snap(c):
    return tuple(v & ~7 for v in c[:3])


def canvas():
    return Image.new("RGB", (240, 160))


def bands(d, box, top, bottom, steps):
    """A vertical gradient in flat steps, few enough colours for one palette."""
    x0, y0, x1, y1 = box
    h = y1 - y0 + 1
    for i in range(steps):
        a = y0 + h * i // steps
        b = y0 + h * (i + 1) // steps - 1
        d.rectangle((x0, a, x1, b), fill=snap(mix(top, bottom, i / max(steps - 1, 1))))


def window(im, box, alpha=208):
    w = Image.new("RGBA", (240, 160))
    ImageDraw.Draw(w).rounded_rectangle(box, 3, fill=GLASS + (alpha,), outline=EDGE + (255,))
    base = im.convert("RGBA")
    base.alpha_composite(w)
    return base.convert("RGB")


def repeated(name, left, width):
    """One strip of an image repeated: a halfbody's backdrop shares VRAM with its art, so it repeats tiles."""
    src = Image.open(os.path.join(GFX, name)).convert("RGB").crop((8, 0, 248, 160))
    strip = src.crop((left, 0, left + width, 160))
    for x in range(0, 240, width):
        src.paste(strip, (x, 0))
    return src


def backdrop(name):
    return Image.open(os.path.join(GFX, name)).convert("RGB").crop((8, 0, 248, 160))


def indexed(images):
    """RGB renders of one picture in different colours -> one image of indices and a palette for each."""
    images = [im.copy() for im in images]
    if len(images) == 1:
        images = [images[0].quantize(15, dither=Image.Dither.NONE).convert("RGB")]
    keys = {}
    out = Image.new("P", (240, 160))
    data = list(zip(*[list(im.getdata()) for im in images]))
    out.putdata([keys.setdefault(tuple(rgb15(c) for c in px), len(keys) + 1) for px in data])
    assert len(keys) <= 15, len(keys)
    pals = []
    for n in range(len(images)):
        words = [0] + [key[n] for key in keys]
        pals.append(words + [0] * (16 - len(words)))
    return out, pals


# ---- Glass: the chapel with glass windows ----

def glass(half):
    im = repeated("Img_StatScreenBG.png", 16, 48) if half else backdrop("Img_StatScreenBG.png")
    for box in (((120, 0, 239, 159), (0, 128, 118, 159)) if half else ((96, 0, 239, 159), (1, 80, 94, 159))):
        im = window(im, box)
    return indexed([im])


# ---- Slash: a colour wedge cut by a diagonal ----

def slash(half):
    """A wedge behind the portrait, cut by a gold diagonal; a diamond crest under an ordinary portrait."""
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
            key = (pair, 1 if max(pair) > 2 and 0 in pair else band if 0 in pair else 0)
            if key not in keys:
                keys.append(key)
            out.putpixel((x, y), keys.index(key) + 1)
    assert len(keys) <= 15, len(keys)

    pals = []
    dark = [(32, 40, 56), (24, 32, 48), (16, 16, 32)]
    for main in FACTIONS:
        shade = dark[2]
        crest = [mix(FACTIONS[0], shade, 0.6), mix(FACTIONS[0], shade, 0.8)]  # player blue for every army
        pal = [(0, 0, 0)]
        for pair, band in keys:
            cols = [dark[band], main, GOLD] + crest
            pal.append(mix(cols[pair[0]], cols[pair[1]], 0.5))
        pals.append([rgb15(c) for c in pal] + [0] * (16 - len(pal)))
    return out, pals


# ---- Stone: a lit panel for the portrait, a flagged floor behind the pages ----

def stone(half):
    split = 120 if half else 96
    plate = 128 if half else 80
    im = canvas()
    d = ImageDraw.Draw(im)
    bands(d, (split, 0, 239, 159), (80, 96, 96), (40, 48, 48), 5)
    for k in range(-240, 480, 32):
        for x0, x1 in ((k, k + 160), (k + 160, k)):
            d.line((x0, 0, x1, 160), fill=(48, 56, 56))
    bands(d, (0, 0, split - 2, plate - 1), (232, 232, 240), (168, 184, 200), 4)
    d.rectangle((0, plate, split - 2, 159), fill=(48, 56, 80))
    d.line((0, plate, split - 2, plate), fill=EDGE)
    d.line((split - 1, 0, split - 1, 159), fill=EDGE)
    return indexed([im])


# ---- Mirror: pages on the left, the portrait on the right ----

def mirror(half):
    split = 119 if half else 143
    plate = 128 if half else 80
    im = canvas()
    d = ImageDraw.Draw(im)
    bands(d, (0, 0, split - 1, 159), (88, 104, 112), (32, 40, 40), 6)
    bands(d, (split + 1, 0, 239, plate - 1), (72, 72, 96), (56, 48, 80), 4)
    d.rectangle((split + 1, plate, 239, 159), fill=(32, 40, 64))
    d.line((split + 1, plate, 239, plate), fill=EDGE)
    d.line((split, 0, split, 159), fill=EDGE)
    return indexed([im])


# ---- Mural: a window for the pages and one for the name, over the green wall; portrait on the right ----

def mural(half):
    im = repeated("Img_StatScreenBG3.png", 96, 48) if half else backdrop("Img_StatScreenBG3.png")
    for box in (((0, 0, 119, 159), (121, 128, 238, 159)) if half else ((0, 0, 143, 159), (145, 80, 238, 159))):
        im = window(im, box)
    return indexed([im])


# ---- Arch: the portrait in the middle (or, for wide pages, at the left), a bar with the name below ----

def arch(side, half):
    renders = []
    centre = (60 if half else 48) if side else 120
    bar = 128 if half else 143  # where the bar at the bottom starts: a halfbody's name is higher
    for main in FACTIONS:
        dark = (16, 24, 40)
        im = canvas()
        d = ImageDraw.Draw(im)
        bands(d, (0, 0, 239, bar - 1), mix(main, dark, 0.55), dark, 4)
        if half:
            d.ellipse((centre - 60, 14, centre + 60, 134), outline=EDGE)
            d.ellipse((centre - 56, 18, centre + 56, 130), outline=mix(EDGE, dark, 0.5))
        else:
            for grow, col in ((4, mix(EDGE, dark, 0.5)), (3, EDGE), (0, mix(main, dark, 0.25))):
                r = 40 + grow
                d.ellipse((centre - r, 44 - grow, centre + r, 44 - grow + 2 * r), fill=col)
                d.rectangle((centre - r, 44 - grow + r, centre + r, bar - 1), fill=col)
            # keystone
            d.polygon([(centre, 31), (centre + 6, 39), (centre, 47), (centre - 6, 39)], fill=GOLD)
            d.rectangle((centre - 50, bar - 4, centre + 50, bar - 1), fill=EDGE)
        # beside a halfbody the page reaches the screen's bottom, so the bar stops at its window
        floor = 159 if half else bar - 1
        for box in (((119 if half else 96, 0, 239, floor),) if side else ((0, 16, 78, bar - 2), (161, 16, 239, bar - 2))):
            im = window(im, box, 232)
        d = ImageDraw.Draw(im)
        right = 117 if half else 239
        d.rectangle((0, bar, right, 159), fill=(16, 16, 32))
        d.line((0, bar, right, bar), fill=EDGE)
        renders.append(im)
    # one palette holds 15 colours: cut all four renders down together
    joined = Image.new("RGB", (240, 160 * len(renders)))
    for i, im in enumerate(renders):
        joined.paste(im, (0, 160 * i))
    for i, im in enumerate(renders):
        renders[i] = im.point(lambda v: v & ~7)
    return indexed(renders)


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


def main():
    lines = ["#pragma once", "", "/* Generated by ../gen.py */"]
    pictures = [
        ("Glass", glass), ("Slash", slash), ("Stone", stone), ("Mirror", mirror), ("Mural", mural),
        ("Arch", lambda half: arch(False, half)), ("ArchSide", lambda half: arch(True, half)),
    ]
    for base, draw in pictures:
        # a halfbody is too wide to stand between a page's two parts: it only takes the side arch
        for half in (False,) if base == "Arch" else (False, True):
            name = base + ("Half" if half else "")
            img, pals = draw(half)
            if half:
                img, tilemap = dedupe(img)
                lines.append("")
                lines.append("static const u16 sStatStyleMap_%s[600] = {" % name)
                for i in range(0, 600, 15):
                    lines.append("\t" + ", ".join(str(t) for t in tilemap[i:i + 15]) + ",")
                lines.append("};")

            flat = []
            for w in pals[0]:
                flat += [(w & 31) << 3, ((w >> 5) & 31) << 3, ((w >> 10) & 31) << 3]
            img.putpalette(flat)
            img.save(os.path.join(HERE, "Gfx", name + ".png"), bits=4)

            lines.append("")
            lines.append("static const u16 sStatStylePal_%s[%d][16] = {" % (name, len(pals)))
            for pal in pals:
                words = ["0x%04X" % w for w in pal]
                lines.append("\t{")
                lines.append("\t\t" + ", ".join(words[:8]) + ",")
                lines.append("\t\t" + ", ".join(words[8:]) + ",")
                lines.append("\t},")
            lines.append("};")
    with open(os.path.join(HERE, "Source", "StatStyleData.h"), "w") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
