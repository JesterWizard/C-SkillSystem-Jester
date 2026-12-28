#!/usr/bin/env python3
"""Cut the end credits fonts and title flourish out of FE8's staff reel.

Usage (from the repo root): python3 Standalone/credits_roll/staff_font.py fe8.gba

Writes Source/StaffFont.h. The staff reel is pre-rendered pictures, so each
line of known text is split into letters by dynamic programming. Letters the
reel never uses are drawn by hand below, in the same style.
"""
import collections
import os
import statistics
import struct
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROM = open(sys.argv[1], "rb").read()

# Staff palette greys (BGR555 index -> grey level), index 0 is transparent
LEVELS = [240, 200, 176, 136, 104, 64]


def lz77(o):
    o &= 0x1FFFFFF
    size = int.from_bytes(ROM[o + 1:o + 4], "little")
    o += 4
    out = bytearray()
    while len(out) < size:
        flags = ROM[o]
        o += 1
        for i in range(8):
            if len(out) >= size:
                break
            if flags & (0x80 >> i):
                v = (ROM[o] << 8) | ROM[o + 1]
                o += 2
                for _ in range((v >> 12) + 3):
                    out.append(out[-((v & 0xFFF) + 1)])
            else:
                out.append(ROM[o])
                o += 1
    return bytes(out)


def word(a):
    return struct.unpack_from("<I", ROM, a & 0x1FFFFFF)[0]


def reel_page(i):
    """Staff reel page i as a greyscale picture."""
    ent = word(0x08206E24 + 20 * i)
    tiles, tsa = lz77(word(ent)), lz77(word(ent + 4))
    w, h = tsa[0] + 1, tsa[1] + 1
    entries = struct.unpack_from("<%dH" % (w * h), tsa, 2)
    im = Image.new("L", (w * 8, h * 8))
    for y in range(h):
        for x in range(w):
            e = entries[(h - 1 - y) * w + x]
            n = e & 0x3FF
            for yy in range(8):
                for xx in range(8):
                    sx = 7 - xx if e & 0x400 else xx
                    sy = 7 - yy if e & 0x800 else yy
                    off = n * 32 + sy * 4 + sx // 2
                    v = (tiles[off] >> (4 * (sx & 1))) & 15 if off < len(tiles) else 0
                    im.putpixel((x * 8 + xx, y * 8 + yy), LEVELS[v - 1] if 0 < v <= 6 else 0)
    return im


PAGES = {}


def load(i):
    if i not in PAGES:
        PAGES[i] = reel_page(i)
    return PAGES[i]


def rows(im):
    W,H=im.size; used=[any(im.getpixel((x,y)) for x in range(W)) for y in range(H)]
    out=[];y=0
    while y<H:
        if used[y]:
            s=y
            while y<H and used[y]: y+=1
            out.append((s,y))
        y+=1
    return out


# The text on each reel page, top to bottom ("H:" is a heading, "*" the title)
TEXT = {
0:["*","H:EXECUTIVE PRODUCER","Satoru Iwata","H:PRODUCERS","Tohru Narihiro","Hitoshi Yamagami","H:PRODUCT MANAGER","Kenji Imai"],
2:["H:DIRECTORS","Sachiko Wada","Taiki Ubukata","Kentaro Nishimura","H:COORDINATORS","Ryuichiro Kouguchi","Toyohisa Tanabe","Yoshimasa Arita"],
4:["H:MAIN PROGRAM","Hiroyuki Fujiwara","H:PROGRAM","Makoto Katayama","Junzo Akatsuka","Kensaku Fujita","H:PROGRAM SUPPORT","Yuji Ohashi","Takanori Hino"],
6:["H:SCENARIO","Kouhei Maeda","H:SCENARIO SUPPORT","Sachiko Wada","Taiki Ubukata","Kenji Matsuura","Ikuko Mikami","Naomi Masuda"],
8:["H:MAIN DESIGN FACE DESIGN","Sachiko Wada","H:GRAPHIC DESIGN","Ryo Hirata","Kyouko Kasuga","Daisuke Izuka","Yuji Nakamoto","Erina Makino","Shiho Tsutsuji","Yoshimori Aisaka","Tomoko Fukumoto","Toshifumi Onishi","Shuya Takaoka","Syuuichi Kajihara","Naoki Fukuda","Katsuyoshi Koya"],
9:["Satoshi Kashiwa","Mitsuyasu Nomoto"],
11:["H:GRAPHIC SUPPORT","Toshiyuki Nagahara","H:LAYOUT","Makoto Shimojo","H:OPENING & ENDING DEMO","Hiroyuki Hayashi"],
13:["H:SOUND SUPERVISOR","Yuka Tsujiyoko","H:SOUND COMPOSITION","Saki Haruyama","Yoshihiko Kitamura","Yoshito Hirano","H:SOUND EFFECTS","Kaoru Kita"],
15:["H:ARTWORK","Yasuo Inoue","Kazuya Yoshioka","H:PUBLISHMENT","Yusuke Kitanishi","Yoshimasa Arita","Ryuta Kaimoto"],
17:["H:SPECIAL THANKS","Ryoichi Kitanishi","Kozo Ikuno","Toshiyuki Nakamura","Masahiro Nakamori","Toshio Sengoku","Taeko Kaneda","Masayuki Horikawa","Masahiro Higuchi","Yoshifumi Yamashita","Yasushi Adachi","Akitomo Tanaka","Norihiko Kawabata","Takashi Hamamura","Masanori Kusumoto","Shuichi Narusawa"],
18:["Flagship","Super Mario Club","North American Localization","H:LOCALIZATION MANAGEMENT","Jeff Miller","Leslie Swan","Bill Trinen","H:LOCALIZATION","Rich Amtower","Ann Lin","Tim O'Leary","Chiko Fukanaga"],
19:["Thomas Connery","Scot Ritchey","H:PRODUCT TESTING","Yoshinobu Mantani","Kyle Hudson","Sean Egan","Teresa Lillygren","Mika Kurosawa","David Santiago","Jeffrey Storbo","H:SPECIAL THANKS","Tatsumi Kimishima","Mike Fukuda"],
}


lines = []
for page, texts in TEXT.items():
    im = load(page)
    found = rows(im)
    assert len(found) == len(texts), page
    for (s, e), t in zip(found, texts):
        if t == "*":
            continue
        kind = "N"
        if t.startswith("H:"):
            t, kind = t[2:], "H"
        lines.append((page, s, e, kind, t))


# Letters the reel never uses, upright; they are slanted like the reel's when built.
# "|" separates rows, "#" is white, "+" grey. Name letters sit on rows 1-10.
HAND_NAMES = {
    "G": "  +##+ | ##  ##|##    +|##     |##     |##  ###|##   ##|+#+  ##| +##+##|   ++  ",
    "P": "+####+ | ##  ##| ##   #| ##  ##| ##+##+| ##    | ##    | ##    | ##    |####   ",
    "Q": "  +##+ | ##  ##|##    #|##    ##|##    ##|##    ##|##    ##|+#+ # #+| +####+|    +##+",
    "V": "###    ##| ##    #+| ##    # | +#+  +# |  ##  #  |  ##  +  |  +#+#   |   ###   |   +#+   |    +    ",
    "X": "##+  ##| ##  #+| +# ## |  ###  |  +#+  |  ###  | ## ## | #+ +#+|##   ##|##   ##",
    "Z": "#######|#+  +# |   +#+ |   ##  |  +#+  |  ##   | +#+   | ##    |##   +#|#######",
    "g": "||| +##+#| ## ## |##  ## |##  ## |##  ## | +## ##| ++ ## |    ## |##  #+ | +##+  ",
    "q": "||| +##+#| ## ## |##  ## |##  ## |##  ## | +## ##| ++ ## |    ## |    ## |   ####",
    "x": "|||##+ +#| ## ##| +###+|  ##  | +##+ | ## ## |## +##",
    "0": " +##+ | #+ ## |##  ##|##  ##|##  ##|##  ##|##  ##|##  ##| ## #+| +##+ ",
    "1": "  +# | ### |  ## |  ## |  ## |  ## |  ## |  ## |  ## | ####",
    "2": " +##+ |#+ +##|   ## |   ## |  +#+ |  ##  | +#+  | ##   |##  +#|######",
    "3": " +##+ |#+ +##|    ##|   +#+| +##+ |    ##|    ##|    ##|#+ ##+| +##+ ",
    "4": "    +#|   +##|   #+#|  #+ #| +#  #|+#   #|######|    ##|    ##|   +##+",
    "5": " #####| ##   | ##   | #### |    ##|    ##|    ##|    ##|#+ #+ | +##+ ",
    "6": "  +##+| +#+  |+#+   |##    |####+ |##  ##|##  ##|##  ##| ## #+| +##+ ",
    "7": "######|#+  ##|    #+|   ## |   #+ |  ##  |  #+  | ##   | ##   | ##   ",
    "8": " +##+ |##  ##|##  ##|+#++#+| +##+ |##  ##|##  ##|##  ##| ## #+| +##+ ",
    "9": " +##+ |##  ##|##  ##|##  ##| +####|    ##|   +#+|   ## | +#+  |+##+  ",
    ".": "||||||||##|##",
    ",": "||||||||##|##| #|#",
    "!": " ##| ##| ##| ##| ##| #+| #+|   | ##| ##",
    "?": " +##+ |##  ##|    ##|   +#+|  +#+ |  ##  |  #+  |      |  ##  |  ##  ",
    ":": "|||##|##||||##|##",
    "-": "|||||####|####",
    "'": "##|##|#+|#",
    "&": "  +#+ | ## ##| ## ##|  ##+ | +##  |#+##+#|#+ +##|##  ##|##  ##| +##+##",
    "(": "  +#| +#+| ## |##  |##  |##  |##  | ## | +#+|  +#",
    ")": "#+  |+#+ | ## |  ##|  ##|  ##|  ##| ## |+#+ |#+  ",
    "/": "    ##|    #+|   ## |   #+ |  ##  |  #+  | ##   | #+   |##    |#+    ",
    "_": "|||||||||||######",
}
# Heading letters sit on rows 9-14
HAND_HEADINGS = {
    "J": "  ###|   # |   # |   # |#  # | ##  ",
    "Q": " ### |#   #|#   #|# # #|#  # | ## #",
    "0": " ### |#   #|#   #|#   #|#   #| ### ",
    "1": "  #  | ##  |  #  |  #  |  #  | ### ",
    "2": " ### |#   #|   # |  #  | #   |#####",
    "3": "#### |    #| ### |    #|    #|#### ",
    "4": "   # |  ## | # # |#  # |#####|   # ",
    "5": "#####|#    |#### |    #|    #|#### ",
    "6": " ### |#    |#### |#   #|#   #| ### ",
    "7": "#####|    #|   # |  #  |  #  |  #  ",
    "8": " ### |#   #| ### |#   #|#   #| ### ",
    "9": " ### |#   #|#   #| ####|    #| ### ",
    ".": "|||||#",
    ",": "||||##|# ",
    "-": "|||####",
    "'": "#|#",
    ":": "|#|||#",
    "/": "    #|   # |   # |  #  | #   |#    ",
    "!": "#|#|#|#||#",
    "?": " ### |#   #|   # |  #  |     |  #  ",
}


# Typical letter widths, the starting guess for the split
FIRST_GUESS = dict(a=6, b=6, c=5, d=7, e=5, f=5, g=6, h=6, i=3, j=3, k=6, l=3, m=9, n=6, o=6, p=6, q=6,
                   r=5, s=5, t=4, u=6, v=6, w=9, x=6, y=6, z=5, M=10, W=10, I=4)
FIRST_GUESS.update({"'": 2, "&": 8})
FIRST_GUESS_HEADING = dict(I=3, M=7, W=8)


def guess(c, kind):
    if kind == "H":
        return FIRST_GUESS_HEADING.get(c, 5)
    return FIRST_GUESS.get(c, 7)


def split_lines(kind, slant, rounds=8):
    """Split every line into letters: cut the slanted-upright line at the columns with the least ink, keeping each
    letter close to the width it has elsewhere. Returns the samples per letter, their widths and the total cost."""
    data = []
    for page, s, e, k, text in lines:
        if k != kind:
            continue
        im = load(page)
        cell = s - s % (16 if kind == "N" else 8)
        pix = {}
        for y in range(s, e):
            for x in range(im.width):
                v = im.getpixel((x, y))
                if v:
                    pix[(x, y)] = (v, x + round((y - (cell + 8)) * slant))
        data.append((cell, text, pix))

    widths = {}
    for _ in range(rounds):
        samples = collections.defaultdict(list)
        total = 0
        for cell, text, pix in data:
            ink = collections.Counter()
            for v, u in pix.values():
                ink[u] += v * v / 65025
            lo, hi = min(ink), max(ink) + 1
            n = len(text)
            best = [{} for _ in range(n + 1)]
            best[0][lo] = (0, None)
            for j, c in enumerate(text):
                for p, (cost, _prev) in best[j].items():
                    m = widths.get(c, guess(c, kind))
                    for q in range(p + 1, min(p + (10 if c == " " else 15), hi + 1)):
                        if c == " ":
                            new = cost + 8 * sum(ink[u] for u in range(p, q)) + 0.3 * (q - p - (4 if kind == "N" else 3)) ** 2
                        elif q - p < 2:
                            continue
                        else:
                            cut = ink[q] + ink[q - 1] if q < hi else 0
                            empty = 20 if not any(ink[u] for u in range(p, q)) else 0
                            new = cost + cut + 0.6 * (q - p - m) ** 2 + empty
                        if q not in best[j + 1] or new < best[j + 1][q][0]:
                            best[j + 1][q] = (new, p)
            total += best[n][hi][0]
            q = hi
            for j in range(n, 0, -1):
                p = best[j][q][1]
                c = text[j - 1]
                if c != " ":
                    glyph = {(x - p, y - cell): v for (x, y), (v, u) in pix.items() if p <= u < q}
                    samples[c].append((q - p, glyph))
                q = p
        widths = {c: statistics.median(w for w, _g in s) for c, s in samples.items()}
    return samples, widths, total


def extract(kind, slants):
    samples, widths, _total = min((split_lines(kind, k) for k in slants), key=lambda r: r[2])

    def distance(a, b):
        return sum(abs(a[1].get(p, 0) - b[1].get(p, 0)) for p in set(a[1]) | set(b[1]))

    font = {}
    for c, found in samples.items():
        width = round(widths[c])
        same = [s for s in found if s[0] == width] or found
        # the sample most like the others
        width, glyph = min(same, key=lambda a: sum(distance(a, b) for b in same[:25]))
        if kind == "H":
            glyph = {(x, y + 8): v for (x, y), v in glyph.items()}
        font[c] = (width, glyph)
    return font


def hand_glyph(art, top, slant):
    glyph = {}
    for row, line in enumerate(art):
        y = top + row
        shift = round((top + len(art) / 2 - y) * slant)
        for x, ch in enumerate(line):
            if ch != " ":
                glyph[(x + shift, y)] = {"#": 240, "+": 176, ".": 104}[ch]
    return glyph


def build_font(kind, font, hand, top, slant):
    for c, rows_of_art in hand.items():
        if c not in font:
            art = rows_of_art.split("|")
            font[c] = (max(len(r) for r in art) + 2, hand_glyph(art, top, slant))
    return font


def tighten(font):
    """The reel's "k" kicks out under the next letter: take a pixel off its advance."""
    width, glyph = font["k"]
    font["k"] = (width - 1, glyph)
    return font


def pack(glyph):
    """16 rows of 3 words: 24 pixels, 4 bits each, starting 4 pixels left of the pen."""
    out = [[0, 0, 0] for _ in range(16)]
    for (x, y), v in glyph.items():
        x += 4
        if 0 <= x < 24 and 0 <= y < 16:
            index = 1 + min(range(6), key=lambda i: abs(LEVELS[i] - v))
            out[y][x // 8] |= index << (4 * (x % 8))
    return out


def title_art():
    """The flourish around "Staff": the grey pixels of the title, without the word."""
    im = load(0)
    top = rows(im)[0][0] - 2
    words = []
    for ty in range(4):
        for tx in range(30):
            for y in range(8):
                value = 0
                for x in range(8):
                    if im.getpixel((tx * 8 + x, top + ty * 8 + y)) == LEVELS[4]:
                        value |= 5 << (4 * x)
                words.append(value)
    return words


def main():
    fonts = [
        ("StaffNameFont", tighten(build_font("N", extract("N", [0.2, 0.3, 0.4]), HAND_NAMES, 1, 0.25))),
        ("StaffHeadingFont", build_font("H", extract("H", [0.15, 0.25, 0.35]), HAND_HEADINGS, 9, 0.25)),
    ]
    with open(os.path.join(HERE, "Source", "StaffFont.h"), "w") as f:
        f.write("/* Generated by ../staff_font.py from FE8's staff reel. Do not edit. */\n\n")
        f.write("struct StaffGlyph {\n\tu8 advance;\n\tu32 rows[16][3];\n};\n\n")
        for name, font in fonts:
            chars = sorted(font)
            f.write("static const char %sChars[] = \"%s\";\n\n" % (name, "".join(chars).replace("\\", "\\\\").replace('"', '\\"')))
            f.write("static const struct StaffGlyph %s[] = {\n" % name)
            for c in chars:
                width, glyph = font[c]
                f.write("\t{ %d, {\n" % width)
                for row in pack(glyph):
                    f.write("\t\t{ 0x%08X, 0x%08X, 0x%08X },\n" % tuple(row))
                f.write("\t} },\n")
            f.write("};\n\n")
        f.write("/* The title flourish: 30x4 tiles */\nstatic const u32 StaffTitleArt[] = {\n")
        words = title_art()
        for i in range(0, len(words), 8):
            f.write("\t" + " ".join("0x%08X," % w for w in words[i:i + 8]) + "\n")
        f.write("};\n")


if __name__ == "__main__":
    main()
