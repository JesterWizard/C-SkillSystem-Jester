#!/usr/bin/env python3
"""Turn a 240x160 picture into the data StaffPictures needs.

Usage: python3 png2picture.py Images/name.png

Writes Images/name.img.bin (LZ77, 600 8bpp tiles) and Images/name.pal.bin
(256 colours). Colour 0 is black; the picture keeps up to 255 others.
"""
import struct
import sys

from PIL import Image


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


def main(path):
    im = Image.open(path).convert("RGB")
    if im.size != (240, 160):
        sys.exit("%s: the picture must be 240x160, not %dx%d" % (path, *im.size))
    # to the GBA's 15-bit colour first, so no palette slot is wasted
    im = im.point(lambda v: v & 0xF8)
    pal = im.quantize(255, dither=Image.Dither.FLOYDSTEINBERG)
    colours = pal.getpalette()[:255 * 3]
    pixels = pal.load()

    tiles = bytearray()
    for ty in range(20):
        for tx in range(30):
            for y in range(8):
                for x in range(8):
                    tiles.append(pixels[tx * 8 + x, ty * 8 + y] + 1)

    words = [0]
    for i in range(0, len(colours), 3):
        r, g, b = (c >> 3 for c in colours[i:i + 3])
        words.append(r | g << 5 | b << 10)
    words += [0] * (256 - len(words))

    base = path.rsplit(".", 1)[0]
    with open(base + ".img.bin", "wb") as f:
        f.write(lz77(bytes(tiles)))
    with open(base + ".pal.bin", "wb") as f:
        f.write(struct.pack("<256H", *words))
    used = len({words[p] for p in set(tiles)})
    print("%s: %d colours" % (path, used))


if __name__ == "__main__":
    for arg in sys.argv[1:]:
        main(arg)
