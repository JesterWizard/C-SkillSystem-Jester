#!/usr/bin/env python3
"""Make a picture for the credits roll.

Usage: python3 png2picture.py photo.jpg [Images/photo.png]

Takes an image of any size. It is cropped to 3:2, scaled to 240x160 with
bilinear filtering and dithered to up to 255 colours plus black, which hides
the banding of the GBA's 15-bit colour. The result is a PNG the installer
links as it is (without a second name, the input is overwritten).

The PNG is saved uncompressed, so the game can read it in place. Saving it
again in an image editor breaks that: run this on it again.
"""
import random
import struct
import sys
import zlib
from collections import Counter

from PIL import Image, ImageOps


def chunk(kind, data):
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))


def write_png(path, palette, rows):
    """A 240x160 indexed PNG with its pixels in one uncompressed block."""
    raw = b"".join(b"\0" + row for row in rows)
    stored = b"\x78\x01\x01" + struct.pack("<HH", len(raw), len(raw) ^ 0xFFFF)
    stored += raw + struct.pack(">I", zlib.adler32(raw))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n"
                + chunk(b"IHDR", struct.pack(">IIBBBBB", 240, 160, 8, 3, 0, 0, 0))
                + chunk(b"PLTE", bytes(c for colour in palette for c in colour))
                + chunk(b"IDAT", stored)
                + chunk(b"IEND", b""))


def to15(rgb):
    """The nearest GBA colour, as 5-bit channels."""
    return tuple((c * 31 + 127) // 255 for c in rgb)


def choose_colours(im):
    """Up to 255 different GBA colours for the picture."""
    # per-channel noise shows which 15-bit colours dithering can make use of
    seen = Counter()
    rng = random.Random(0)
    for rgb in im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata():
        noise = rng.random() - 0.5
        seen[tuple(min(31, max(0, round(c * 31 / 255 + noise))) for c in rgb)] += 1

    found = im.quantize(255, kmeans=3).getpalette()[:255 * 3]
    colours = {to15(found[i:i + 3]) for i in range(0, len(found), 3)}

    # several of those land on one GBA colour: fill the free slots with the
    # colours that are furthest from the palette, weighted by how common
    def error(a, b):
        return sum((x - y) ** 2 for x, y in zip(a, b))

    far = {c: min(error(c, p) for p in colours) for c in seen if c not in colours}
    while len(colours) < 255 and far:
        best = max(far, key=lambda c: far[c] * seen[c])
        colours.add(best)
        del far[best]
        for c in far:
            far[c] = min(far[c], error(c, best))
    return sorted(colours)


def main(path, out=None):
    im = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
    im = ImageOps.fit(im, (240, 160), Image.Resampling.BILINEAR)
    out = out or path.rsplit(".", 1)[0] + ".png"

    # choose GBA colours, then dither against them
    colours = choose_colours(im)
    pal = Image.new("P", (1, 1))
    full = [c * 255 // 31 for colour in colours for c in colour]
    pal.putpalette(full + full[:3] * (256 - len(colours)))
    pixels = im.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG).load()

    # palette entry 0 is the black behind everything
    rows = [bytes(pixels[x, y] + 1 if pixels[x, y] < len(colours) else 1 for x in range(240)) for y in range(160)]
    palette = [(0, 0, 0)] + [tuple(c * 255 // 31 for c in colour) for colour in colours]
    palette += [(0, 0, 0)] * (256 - len(palette))
    write_png(out, palette, rows)
    print("%s: %d colours" % (out, len({palette[i] for row in rows for i in row})))


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*sys.argv[1:])
