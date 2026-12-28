#!/usr/bin/env python3
"""Turn a picture into the data StaffPictures needs.

Usage: python3 png2picture.py picture.png [...]

Takes an image of any size. It is cropped to 3:2, scaled to 240x160 with
bilinear filtering and dithered, which hides the banding of the GBA's 15-bit
colour. Writes name.bin next to it: 256 palette entries (colour 0 black, up to
255 others), then the 600 8bpp tiles, LZ77 compressed.
"""
import random
import struct
import sys
from collections import Counter

from PIL import Image, ImageOps


def lz77(data):
    """GBA BIOS LZ77, safe for VRAM (matches are at least 2 bytes back)."""
    out = bytearray(b"\x10" + len(data).to_bytes(3, "little"))
    seen = {}
    i = 0
    while i < len(data):
        flags_at = len(out)
        out.append(0)
        for bit in range(8):
            if i >= len(data):
                break
            best_len, best_dist = 0, 0
            for j in reversed(seen.get(data[i:i + 3], ())):
                if i - j > 0x1000:
                    break
                if i - j < 2:
                    continue
                n = 0
                while n < 18 and i + n < len(data) and data[j + n] == data[i + n]:
                    n += 1
                if n > best_len:
                    best_len, best_dist = n, i - j
                    if n == 18:
                        break
            step = best_len if best_len >= 3 else 1
            if step > 1:
                out[flags_at] |= 0x80 >> bit
                v = ((best_len - 3) << 12) | (best_dist - 1)
                out += bytes((v >> 8, v & 0xFF))
            else:
                out.append(data[i])
            for k in range(i, i + step):
                seen.setdefault(data[k:k + 3], []).append(k)
            i += step
    while len(out) % 4:
        out.append(0)
    return bytes(out)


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


def main(path):
    im = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
    im = ImageOps.fit(im, (240, 160), Image.Resampling.BILINEAR)

    # choose GBA colours, then dither against them
    colours = choose_colours(im)
    pal = Image.new("P", (1, 1))
    full = [c * 255 // 31 for colour in colours for c in colour]
    pal.putpalette(full + full[:3] * (256 - len(colours)))
    pixels = im.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG).load()

    tiles = bytearray()
    for ty in range(20):
        for tx in range(30):
            for y in range(8):
                for x in range(8):
                    p = pixels[tx * 8 + x, ty * 8 + y]
                    tiles.append(p + 1 if p < len(colours) else 1)

    words = [0] + [r | g << 5 | b << 10 for r, g, b in colours]
    words += [0] * (256 - len(words))

    base = path.rsplit(".", 1)[0]
    with open(base + ".bin", "wb") as f:
        f.write(struct.pack("<256H", *words) + lz77(bytes(tiles)))
    print("%s: %d colours" % (path, len({words[p] for p in set(tiles)})))


if __name__ == "__main__":
    for arg in sys.argv[1:]:
        main(arg)
