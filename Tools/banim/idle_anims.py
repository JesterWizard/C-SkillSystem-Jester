#!/usr/bin/env python3
"""Make the data of the idle battle animations (Documentation/Features/IdleBattleAnims.md).

Usage:
  python3 Tools/banim/idle_anims.py [ROM] [OUT_DIR] [--export NAME...]

--export writes the drawings of the named idles (names as in IDLES) as PNGs to paint in Tools/banim/idle_frames/NAME.
An idle with a folder there is built from its PNGs. The build runs this script when one changes.

ROM is a clean FE8U ROM (default fe8.gba); OUT_DIR defaults to Kernel/Wizardry/IdleBattleAnims/Data.

Each idle's drawings are made here from an animation's standing frame by moving its pixels one pixel up or down: no new
colours are drawn (a blink paints the eye with the face's skin colour and a lid line). The frame comes from the clean
ROM, or for a custom animation from its files in Contents/BattleAnims. Everything above the feet moves as one piece
(see IDLES for each sprite's numbers).

The output is the drawings' sprite sheets, their OBJ lists for both sides, the beats of each loop and the list of idles
that Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c reads while a unit stands in battle.
"""
import collections
import hashlib
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gallery'))

import rom_extract as R  # noqa: E402
from banimpack import huff_unpack, lz77_compress_optimal  # noqa: E402

ANIMS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Contents', 'BattleAnims')
FRAMES_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'idle_frames')
MARGIN = 8  # room to paint around an exported idle
STAND_MODES = (8, 9, 10)  # standing, and standing when the foe is further away
# The body's height on each beat of the loop (negative is up)
CHEST = (0, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 0)
BLINK_BEAT = 5
SKIN = 3

SHEET_W, SHEET_H = R.SHEET_BYTES // (8 * 32), 8  # tiles
# (width, height) in tiles: (attr0 shape, attr1 size)
SHAPES = {(1, 1): (0, 0), (2, 2): (0, 1), (4, 4): (0, 2), (8, 8): (0, 3), (2, 1): (1, 0), (4, 1): (1, 1),
          (4, 2): (1, 2), (8, 4): (1, 3), (1, 2): (2, 0), (1, 4): (2, 1), (2, 4): (2, 2), (4, 8): (2, 3)}
END_OAM = struct.pack('<HHHhhH', 1, 0, 0, 0, 0, 0)


def frame(sheet, oam, off):
    """A vanilla frame as {(x, y): colour}, x and y from the unit's origin."""
    entries, pixels = [], {}
    while oam[off:off + 4] != b'\x01\0\0\0':
        entries.append(struct.unpack_from('<HHHhh', oam, off))
        off += 12
    for a0, a1, a2, x, y in reversed(entries):
        if a0 & 0x100 or a0 == 1:
            continue
        w, h = R.OBJ_SIZE[(a0 >> 14, a1 >> 14)]
        for j in range(h):
            sj = h - 1 - j if a1 & 0x2000 else j
            for i in range(w):
                si = w - 1 - i if a1 & 0x1000 else i
                v = R.tile_pixel(sheet, (a2 & 0x3FF) + (sj // 8) * 32 + si // 8, si % 8, sj % 8)
                if v:
                    pixels[(x + i, y + j)] = v
    return pixels


def list_key(oam, off):
    """A number for an OBJ list that both sides' lists share (they differ in x and flips): tells apart two animations
    whose standing frames are at the same offset of the same sheet (IdleBattleAnims.c works it out the same way)"""
    key = 0
    while oam[off:off + 4] != b'\x01\0\0\0':
        attr0, _attr1, attr2, _x, y = struct.unpack_from('<HHHHH', oam, off)
        for value in (attr0, attr2, y):
            key = (key * 31 + value) & 0xFFFFFFFF
        off += 12
    return key


def bob(plant, moving=(), shadow_top=12, outline_moves=True, feet=(), backfill=False,
        outline=(), still=None, blink=None):
    """Motion: everything moves up and sinks as one piece over planted feet, so nothing moves against anything else and
    no gap can open.

    plant       the first row that stays on the ground (feet and shadow)
    moving      (first x, last x) columns where something reaches below that row and still moves (a blade, a tail)
    shadow_top  in those columns, dark pixels from this row down are the shadow's: they stay
    outline_moves  whether those dark pixels also move (they are the thing's outline as well)
    feet        (first x, last x, first y) areas inside those columns that stay on the ground all the same, in front
    backfill    where something lifts off the rows from shadow_top down, the shadow shows
    still       (first x, last x) columns that don't move at all (a ballista beside its archer)
    outline     bare places beside the sprite that get the dark outline colour, where its frame lacks one
    blink       {(x, y): colour} painted over the standing frame for the blink
    """
    def beats(stand):
        assert not set(outline) & set(stand)
        stand = {**stand, **{spot: 15 for spot in outline}}
        low = max(y for _, y in stand)
        shadow = collections.Counter(v for (x, y), v in stand.items() if y >= low - 2).most_common(1)[0][0]
        ground, body = {}, {}
        for (x, y), v in stand.items():
            if still and still[0] <= x <= still[1]:
                ground[(x, y)] = v
            elif y < plant:
                body[(x, y)] = v
            elif not any(first <= x <= last for first, last in moving) or any(
                    first <= x <= last and y >= top for first, last, top in feet):
                ground[(x, y)] = v
            elif v == shadow and y >= shadow_top:
                ground[(x, y)] = v
                if outline_moves:
                    body[(x, y)] = v
            else:
                body[(x, y)] = v

        out = []
        for k, offset in enumerate(CHEST):
            drawing = dict(ground)
            drawing.update({(x, y + offset): v for (x, y), v in body.items()})
            if offset < 0:  # the row above the feet repeats
                for (x, y), v in body.items():
                    if y == plant - 1 and (x, plant) in ground:
                        drawing.setdefault((x, y), v)
            drawing.update({(x, y): v for (x, y), v in ground.items() if v != shadow and any(
                first <= x <= last and y >= top for first, last, top in feet)})
            if backfill:
                for (x, y) in stand:
                    if y >= shadow_top:
                        drawing.setdefault((x, y), shadow)
            if k == BLINK_BEAT and blink:
                for (x, y), v in blink.items():
                    assert (x, y) in body, (x, y)
                    drawing[(x, y + offset)] = v
            out.append(drawing)
        return out

    return beats


def shut(x, y, line=15, skin=SKIN):
    """An eye two pixels wide and two tall whose right column is at x and upper row at y: skin where the lash was, a
    dark lid line below it"""
    return {(x - 1, y): skin, (x, y): skin, (x - 1, y + 1): line, (x, y + 1): line}


def vanilla(anim_id):
    """A clean ROM's animation: {mode: (sheet's event line, OBJ list offset, the frame's pixels)}"""
    def source(rom):
        modes_p, script_p, oam_r_p = R.read_entry(rom, anim_id)[:3]
        raw = R.lz77_decompress(rom, script_p - R.ROM_BASE)
        words = struct.unpack('<%dI' % (len(raw) // 4), raw)
        oam = R.lz77_decompress(rom, oam_r_p - R.ROM_BASE)
        left = R.lz77_decompress(rom, R.read_entry(rom, anim_id)[3] - R.ROM_BASE)
        out = {}
        for mode in STAND_MODES:
            first = struct.unpack_from('<I', rom, modes_p - R.ROM_BASE + 4 * mode)[0] // 4
            assert words[first] >> 24 == 0x86
            sheet, off = words[first + 1], words[first + 2]
            assert list_key(oam, off) == list_key(left, off), (anim_id, mode)
            out[mode] = ('WORD 0x%08X' % sheet, off, frame(R.read_sheet(rom, sheet), oam, off), list_key(oam, off))
        return out

    source.palette = lambda rom: R.lz77_decompress(rom, R.read_entry(rom, anim_id)[4] - R.ROM_BASE)
    return source


def custom(folder, prefix):
    """The same from a custom animation of the repo (Tools/banim/feditor_dump.py output)"""
    def source(_rom):
        base = os.path.join(ANIMS_DIR, folder, prefix + '_')

        def load(name):
            with open(base + name, 'rb') as f:
                return f.read()

        with open(os.path.join(ANIMS_DIR, folder, prefix + '.event')) as f:
            text = f.read()
        # The script is compressed, with each sheet's address written byte by byte: number the sheets instead
        script = bytearray()
        for line in text[text.index(prefix + '_Script:'):].splitlines()[1:]:
            pointer = re.match(r'BANIM_PTR_BYTE\(%s_Sheet(\d+), (\d)\)' % prefix, line)
            if pointer:
                script.append(struct.pack('<I', int(pointer.group(1)))[int(pointer.group(2))])
            elif line.startswith('BYTE '):
                script += bytes(int(v, 16) for v in line.split()[1:])
            else:
                break
        raw = R.lz77_decompress(bytes(script), 0)
        words = struct.unpack('<%dI' % (len(raw) // 4), raw)
        modes = load('modes.bin')
        oam = R.lz77_decompress(load('oam_r.lz'), 0)
        out = {}
        for mode in STAND_MODES:
            first = struct.unpack_from('<I', modes, 4 * mode)[0] // 4
            assert words[first] >> 24 == 0x86
            number, off = words[first + 1], words[first + 2]
            sheet = huff_unpack(load('trees.bin'), load('sheet_%d.huff' % number))
            out[mode] = ('POIN %s_Sheet%d' % (prefix, number), off, frame(sheet, oam, off), list_key(oam, off))
        return out

    def palette(_rom):
        with open(os.path.join(ANIMS_DIR, folder, prefix + '_pal.lz'), 'rb') as f:
            return R.lz77_decompress(f.read(), 0)

    source.palette = palette
    return source


def rest(source):
    """An animation that opens with an intro: its idle stands as mode 9 does, the intro's last frame"""
    def last(rom):
        modes = source(rom)
        return {mode: modes[9] for mode in STAND_MODES}

    last.palette = source.palette
    return last


CUSTOM = 'CONFIG_CUSTOM_BATTLE_ANIMS'
# The third-tier classes' animations are installed only with their classes
THIRD_TIER = 'CONFIG_THIRD_TIER_CLASSES'
THIRD_TIER_IDLES = ('AnimDF', 'AnimE2', 'AnimE3', 'Archsage')
# Vanilla leaves the right edge of Eirika's cape in blue: the idle closes it with the dark outline
EIRIKA_CAPE_EDGE = ((15, -1), (15, 0), (16, 1), (16, 2), (16, 3), (16, 4), (16, 5))

# L'Arachel pats her horse, and later it dips its head. She pats with her right arm, on the far side of the horse: it
# reaches from her right shoulder over the horse's head and the hand rests on the crown. Each pose is a picture of the
# arm (colours in hex, '.' leaves the pixel), with its top left at LARACHEL_AT. LARACHEL_BARE is what the arm that
# hung down to the reins leaves uncovered, as (y, first x, colours).
LARACHEL_AT = (-14, -26)
LARACHEL_ARM = {
    'lift': [
        '.................',  # y -26
        '.................',  # y -25
        '.................',  # y -24
        '.................',  # y -23
        '..........333....',  # y -22
        '.........3bbb....',  # y -21
        '.........3761c1..',  # y -20
        '..........33cee1.',  # y -19
        '............dedd.',  # y -18
        '............1dd1.',  # y -17
        '............a113.',  # y -16
        '............a....',  # y -15
        '............a....',  # y -14
        '.................',  # y -13
        '.................',  # y -12
    ],
    'reach': [
        '.................',  # y -26
        '.................',  # y -25
        '.................',  # y -24
        '.......333.......',  # y -23
        '......3bbb1......',  # y -22
        '......3766c......',  # y -21
        '.......33.d1111..',  # y -20
        '..........3ccee1.',  # y -19
        '...........ddedd.',  # y -18
        '...........31dd1.',  # y -17
        '............a113.',  # y -16
        '............a....',  # y -15
        '............a....',  # y -14
        '.................',  # y -13
        '.................',  # y -12
    ],
    'left': [
        '.................',  # y -26
        '.................',  # y -25
        '.................',  # y -24
        '.................',  # y -23
        '.....33311.......',  # y -22
        '....3bbbcc1......',  # y -21
        '....3766ddc1111..',  # y -20
        '........33dccee1.',  # y -19
        '..........3ddedd.',  # y -18
        '...........31dd1.',  # y -17
        '............a113.',  # y -16
        '............a....',  # y -15
        '............a....',  # y -14
        '.................',  # y -13
        '.................',  # y -12
    ],
    'mid': [
        '.................',  # y -26
        '.................',  # y -25
        '.................',  # y -24
        '.................',  # y -23
        '.......3331......',  # y -22
        '......3bbbc......',  # y -21
        '......3766d1111..',  # y -20
        '..........3ccee1.',  # y -19
        '...........ddedd.',  # y -18
        '...........31dd1.',  # y -17
        '............a113.',  # y -16
        '............a....',  # y -15
        '............a....',  # y -14
        '.................',  # y -13
        '.................',  # y -12
    ],
    'right': [
        '.................',  # y -26
        '.................',  # y -25
        '.................',  # y -24
        '.................',  # y -23
        '.................',  # y -22
        '.........3331....',  # y -21
        '........3bbb111..',  # y -20
        '........3766cee1.',  # y -19
        '............dedd.',  # y -18
        '............1dd1.',  # y -17
        '............a113.',  # y -16
        '............a....',  # y -15
        '............a....',  # y -14
        '.................',  # y -13
        '.................',  # y -12
    ],
}
LARACHEL_BARE = [(-19, -2, '..'), (-16, -1, 'aa3'), (-15, -1, 'aa3'), (-14, -1, 'aa31'), (-13, -1, 'aa31'),
                 (-12, -1, 'aa31'), (-11, 0, '83119')]


# The horse blinks and flicks both ears, as (x, y): colour; None clears a pixel
HORSE_SHUT = {(-13, -15): 10, (-12, -15): 10, (-14, -14): 3, (-13, -14): 3, (-12, -14): 3, (-13, -13): 10,
              (-12, -13): 10}
# Both ears flap together, through a halfway step. The far one swings up from the spur at the far left; the near one,
# which lies flat above the eyes at rest, rises as a leaf shape. A row is (y, first x, colours), '.' leaves the pixel.
def pixels(*rows):
    return {(x, y): int(c, 16) for y, x0, colours in rows for x, c in enumerate(colours, x0) if c != '.'}


HORSE_EAR_HALF = {
    **pixels((-16, -20, '33'), (-15, -20, '3773'), (-14, -18, '37')),
    (-19, -14): None,
    **pixels((-21, -14, '3'), (-20, -15, '373'), (-19, -15, '3773'), (-18, -15, '37a73'), (-17, -15, '7aa3')),
    **pixels((-16, -17, '3'), (-15, -17, '7')),
}
HORSE_EAR_UP = {
    **pixels((-19, -20, '3'), (-18, -20, '373'), (-17, -20, '3773'), (-16, -19, '37a3'), (-15, -18, '37a'),
             (-14, -17, '7')),
    (-19, -14): None,
    **pixels((-14, -18, '37'),
             (-23, -14, '3'), (-22, -15, '373'), (-21, -15, '373'), (-20, -16, '37a73'), (-19, -16, '37a73'),
             (-18, -16, '37aa73'), (-17, -15, '7aa3')),
}


def patched(base, patch):
    out = {**base, **patch}
    return {spot: v for spot, v in out.items() if v is not None}


def larachel(stand):
    """L'Arachel's loop: still, a hand brushing the horse's head, still, the horse's head down and up again"""
    # a dark stroke on the horse's neck read as a second eye
    stand = {**stand, (-9, -12): 10, (-9, -11): 10}
    # the tip of the near ear shows at rest too, so that it does not appear from nowhere when it flaps
    stand.update(pixels((-20, -13, '3'), (-19, -14, '37'), (-18, -14, '77')))

    def arm(pose, face=stand):
        out = dict(face)
        x0, y0 = LARACHEL_AT
        rows = [(y, x, colours) for y, x, colours in LARACHEL_BARE]
        rows += [(y, x0, colours) for y, colours in enumerate(LARACHEL_ARM[pose], y0)]
        for y, x, colours in rows:
            for i, c in enumerate(colours, x):
                if c != '.':
                    out[(i, y)] = int(c, 16)
        # close the pinholes left between the arm and the head
        for x in range(-12, 0):
            for y in range(-23, -15):
                if not out.get((x, y)) and out.get((x, y - 1)) and out.get((x, y + 1)):
                    out[(x, y)] = 3
        return out

    def dip(depth, face=stand):
        # the neck pivots by the rider, so the muzzle drops furthest
        head = {(x, y): v for (x, y), v in face.items() if v and (x <= -1 and y <= -6) or (x <= -12 and y <= -4)}
        out = {spot: v for spot, v in face.items() if spot not in head}
        moved = {(x, y + (depth if x <= -9 else (depth * 2 + 1) // 3 if x <= -5 else 0)): v
                 for (x, y), v in head.items()}
        out.update(moved)
        for (x, y), v in moved.items():
            if v and (x, y + 1) not in moved and out.get((x, y + 1), 3) != 3:
                out[(x, y + 1)] = 5 if out[(x, y + 1)] in (5, 8, 15) else 3     # a softer edge on the drape
            if v not in (0, 3) and not out.get((x, y - 1)):
                out[(x, y - 1)] = 3
        if depth:
            # the crest drops away beside the neck: trim the corner that would be left standing on its own
            out[(-4, -17)] = 3
            out.pop((-4, -18), None)
        return out

    blink = {**stand, **shut(3, -24, line=3, skin=6)}
    # her eyelid comes halfway down over the white before and after it shuts
    half, blink = ({**stand, **pixels((-24, 2, '66'), (-23, 2, '32'))}, {**blink, (2, -22): 11})
    wink = [half, blink]
    wink += wink[:1]
    shut_eye = patched(stand, HORSE_SHUT)

    def flap(rest, half, up):
        return [half, up, half, rest, half, up, half]

    flick = flap(stand, patched(stand, HORSE_EAR_HALF), patched(stand, HORSE_EAR_UP))
    reach = [arm('lift'), arm('reach')]
    left, mid, right = arm('left'), arm('mid'), arm('right')
    # the horse closes its eye as she brushes it, and twitches its ear on the last stroke
    closed = {pose: arm(pose, shut_eye) for pose in ('left', 'mid', 'right')}
    stroke = [left] * 2 + [mid] + [right] * 2 + [mid]
    eased = [closed['left']] * 2 + [closed['mid']] + [closed['right']] * 2 + [closed['mid']]
    twitch = [left] * 2 + [mid] + flap(right, arm('right', patched(stand, HORSE_EAR_HALF)),
                                       arm('right', patched(stand, HORSE_EAR_UP))) + [mid]
    pat = reach + [mid] + stroke + eased + twitch + reach[::-1]
    # with its head down it blinks and flaps the ear twice
    low, low_shut = dip(3), dip(3, shut_eye)
    bow = [dip(1), dip(2)] + [low] * 2 + [low_shut] * 2 + [low] * 2 + flap(low, dip(3, patched(stand, HORSE_EAR_HALF)), dip(3, patched(stand, HORSE_EAR_UP))) + [low] * 2 + [dip(2), dip(1)]
    return ([stand] * 3 + flick + [stand] * 2 + wink + [stand] * 2 + [shut_eye] + [stand] * 1 + pat
            + [stand] * 8 + bow + [stand] * 3 + flick + wink + [stand] * 4)


# name, source, motion, the symbol its data needs in the build
IDLES = (
    ('EirikaLord', vanilla(0x03), bob(10, ((-99, -10),), outline_moves=False, outline=EIRIKA_CAPE_EDGE,
                                 blink={(2, -14): SKIN, (3, -14): SKIN}), None),
    ('EirikaGreatLord', custom('Eirika/MasterLord', 'EirikaMasterLordSword'),
     bob(10, ((8, 99),), shadow_top=10, outline_moves=False,
         blink={(-1, -15): 14, (-2, -14): 4, (-1, -14): 4}), CUSTOM),
    ('EirikaHorse', vanilla(0x08), bob(8, blink=shut(7, -28)), None),
    ('EphraimLord', vanilla(0x01), bob(10, ((-99, -12),), blink=shut(2, -15)), None),
    ('EphraimGreatLord', custom('Ephraim/MasterLord', 'EphraimMasterLordLance'),
     bob(10, ((-99, -9), (13, 99)), blink=shut(2, -16)), CUSTOM),
    ('Ross', vanilla(0x92), bob(10, blink=shut(5, -13)), None),
    ('Ewan', vanilla(0x95), bob(10, blink=shut(-3, -11)), None),
    ('Amelia', custom('Amelia', 'AmeliaLance'), bob(10, ((-99, -7),), blink=shut(3, -13)), CUSTOM),
    ('Tethys', vanilla(0x91), bob(10, ((-99, -9), (7, 99)), shadow_top=11, blink=shut(-2, -13)), None),
    ('Gerik', custom('Gerik', 'GerikSword'), bob(10, blink=shut(3, -16)), CUSTOM),
    ('Joshua', custom('Joshua/Myrmidon', 'JoshuaMyrmidonSword'),
     bob(10, ((17, 99),), shadow_top=13, blink=shut(1, -11)), CUSTOM),
    # His robe's hem moves; only the feet and the shadow under it stay
    ('Lyon', vanilla(0x9D),
     bob(10, ((-99, 99),), feet=((-6, -5, 12), (-99, 99, 14)), backfill=True,
         blink=shut(1, -15)), None),
    ('TanaPegasus', custom('Tana', 'TanaLance'),
     bob(8, ((22, 99),), shadow_top=11, blink=shut(5, -23)), CUSTOM),
    ('TanaWyvern', vanilla(0x62), bob(9, ((52, 99),), shadow_top=11), None),
    ('TanaFalco', vanilla(0x69), bob(9, blink={(-5, -20): 14}), None),
    ('Myrrh', vanilla(0xC7), bob(11, blink={(0, -18): 2, (1, -18): 2, (0, -17): 15, (1, -17): 15}), None),
    ('Larachel', custom('LArachel/Troubadour', 'LArachelTroubadourStaff'), larachel, CUSTOM),
    # Nuramon's Archsage: his robe's hem moves with him, as the other robes do
    ('Archsage', rest(custom('ThirdTier/ArchsageNuramon', 'ArchsageNuramonMagic')),
     bob(10, ((-99, 99),), feet=((-5, -2, 13), (5, 10, 13)), backfill=True, blink={(4, -14): 2, (5, -14): 2, (4, -13): 15, (5, -13): 15}), CUSTOM),
)


def cover(tiles):
    """OBJs (x, y, width, height in tiles) that together cover the tiles, greedily"""
    left, objs = set(tiles), []
    while left:
        x, y = min(left, key=lambda t: (t[1], t[0]))
        best = None
        for w, h in SHAPES:
            for x0 in range(x - w + 1, x + 1):
                inside = sum((x0 + i, y + j) in left for i in range(w) for j in range(h))
                # the most new tiles for the least waste
                score = (inside - 0.6 * (w * h - inside), inside)
                if (x, y) in {(x0 + i, y + j) for i in range(w) for j in range(h)} and (not best or score > best[0]):
                    best = (score, x0, y, w, h)
        _, x0, y0, w, h = best
        objs.append((x0, y0, w, h))
        left -= {(x0 + i, y0 + j) for i in range(w) for j in range(h)}
    return objs


def place(used, objs):
    """Sheet positions for the OBJs, marking them used; None if they don't fit"""
    taken, spots = set(used), {}
    for k in sorted(range(len(objs)), key=lambda k: (-objs[k][3], -objs[k][2])):
        _, _, w, h = objs[k]
        for spot in ((u, v) for v in range(SHEET_H - h + 1) for u in range(SHEET_W - w + 1)):
            cells = {(spot[0] + i, spot[1] + j) for i in range(w) for j in range(h)}
            if not cells & taken:
                taken |= cells
                spots[k] = spot
                break
        else:
            return None
    used |= taken
    return spots


# The other sprites' motions. Each row: animation ID, the first planted row, the columns where something reaches
# below it and still moves, and the eye: (x, y) of the upper pixel of its dark column, (x, y, 1) for an eye one pixel
# tall, or None where no eye shows (helmets, hoods, monsters).
FOOT, HORSE, WYVERN = 10, 8, 9
ALL = ((-99, 99),)
L, R_ = -99, 99
MORE = (
    (0x05, HORSE, (), (7, -29)), (0x0B, FOOT, (), (-4, -14, 1)), (0x0D, FOOT, (), (2, -16, 1)),
    (0x0E, FOOT, (), (5, -13)), (0x11, FOOT, ((13, R_),), (1, -12)), (0x13, FOOT, ((13, R_),), (1, -10)),
    (0x15, FOOT, ((9, R_),), (2, -14)), (0x17, FOOT, ((9, R_),), (2, -12)), (0x19, FOOT, (), (-1, -14, 1)),
    (0x1A, FOOT, (), (0, -14, 1)), (0x1C, FOOT, ((-10, 13),), (1, -17)), (0x1D, FOOT, ((-10, 0),), (1, -17)),
    (0x1E, FOOT, ((6, R_),), (2, -17)), (0x20, FOOT, ((L, -7),), (2, -12)), (0x21, FOOT, (), (1, -14, 1)),
    (0x23, FOOT, (), None), (0x24, FOOT, (), None), (0x26, FOOT, (), (1, -13)), (0x28, FOOT, (), (2, -10)),
    (0x2A, FOOT, ((L, -7),), (-1, -14)), (0x2C, FOOT, ((L, -7),), (-1, -13)), (0x2E, HORSE, (), (7, -28)),
    (0x2F, HORSE, (), (2, -27)), (0x31, HORSE, (), (7, -28)), (0x32, HORSE, (), (2, -27)),
    (0x34, HORSE, (), (5, -27)), (0x35, HORSE, (), (5, -27)), (0x37, HORSE, (), (4, -25, 1)),
    (0x38, HORSE, (), (4, -25, 1)), (0x3A, HORSE, (), None), (0x3B, HORSE, (), None), (0x3D, HORSE, (), None),
    (0x3E, HORSE, (), None), (0x40, FOOT, ((L, -10),), None), (0x44, FOOT, (), None),
    (0x45, FOOT, ((L, -14),), None), (0x46, FOOT, (), None), (0x47, FOOT, (), None), (0x4E, HORSE, (), None),
    (0x4F, HORSE, (), None), (0x50, HORSE, (), None), (0x51, HORSE, (), None), (0x58, WYVERN, (), None),
    (0x5C, WYVERN, (), None), (0x5D, WYVERN, (), None), (0x66, WYVERN, (), (-7, -20, 1)),
    (0x68, WYVERN, (), (-4, -20, 1)), (0x6B, FOOT, (), (-1, -13)), (0x6C, FOOT, (), (-2, -11)),
    (0x6D, FOOT, (), (-1, -15)), (0x6E, FOOT, (), (-1, -15)), (0x6F, FOOT, (), (-1, -13)),
    (0x70, FOOT, (), (-1, -13)), (0x71, HORSE, (), (-1, -26)), (0x72, HORSE, (), (0, -26)),
    (0x73, HORSE, (), (-1, -26)), (0x74, HORSE, (), (0, -26)), (0x75, FOOT, (), None),
    (0x76, FOOT, (), (-2, -11, 1)), (0x77, FOOT, ALL, None), (0x78, FOOT, ALL, None), (0x79, FOOT, ALL, None),
    (0x7A, FOOT, ALL, None), (0x7B, FOOT, ALL, None), (0x7C, FOOT, ALL, None), (0x7D, FOOT, (), (0, -14)),
    (0x7F, FOOT, ALL, (0, -14)), (0x80, FOOT, ALL, (2, -10)), (0x82, FOOT, ALL, (-2, -15)),
    (0x83, FOOT, ALL, (2, -12, 1)), (0x86, HORSE, (), (-1, -24, 1)), (0x87, HORSE, (), (-1, -24, 1)),
    (0x88, HORSE, (), (0, -25, 1)), (0x89, FOOT, (), (0, -14)), (0x8B, FOOT, (), (2, -13, 1)),
    (0x8F, FOOT, (), (3, -13)), (0x93, FOOT, (), (4, -13)), (0x96, FOOT, ((L, -6),), (3, -13)),
    (0x98, FOOT, ((L, -5),), (5, -13)), (0x9A, FOOT, ((10, R_),), (-3, -11)), (0x9B, FOOT, (), (0, -15, 1)),
    (0x9E, FOOT, ALL, (1, -14, 1)), (0x9F, FOOT, (), (20, -13)),
    (0xA0, FOOT, (), None), (0xA2, FOOT, ((L, -9),), None), (0xA3, FOOT, (), None), (0xA5, FOOT, (), None),
    (0xAC, HORSE, (), None), (0xAE, FOOT, (), None), (0xAF, FOOT, (), None), (0xB1, FOOT, (), None),
    (0xB2, FOOT, (), None), (0xB3, HORSE, (), None), (0xB4, HORSE, (), None), (0xB8, HORSE, (), None),
    (0xBA, 11, (), None), (0xBC, FOOT, (), None), (0xBD, WYVERN, ((L, -4),), None), (0xC1, None, (), None),
    (0xC2, 99, (), None), (0xC9, FOOT, ((42, R_),), None),
    (0xCD, FOOT, ((L, -2),), (4, -14)), (0xCE, FOOT, ((L, 7),), (12, -14)), (0xCF, FOOT, (), (2, -13, 1)),
    (0xD0, FOOT, (), (6, -13)), (0xD1, FOOT, (), (5, -14)), (0xD4, FOOT, (), (0, -13)),
    (0xD5, FOOT, ((L, -7),), (4, -15)), (0xD6, HORSE, (), (4, -25)), (0xD7, HORSE, (), (5, -27)),
    (0xDB, FOOT, (), (9, -15, 1)), (0xDC, FOOT, ((8, R_),), (6, -13)), (0xDD, FOOT, ((L, -6),), None),
    (0xDF, FOOT, (), (2, -16)), (0xE2, FOOT, ((L, -10),), None), (0xE3, FOOT, (), (5, -13)),
)
# Left still: 0xDE (the gorgon egg). 0xE1 (the Nuramon Archsage) is in IDLES: its standing modes open with an intro
ROBED = {0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7F, 0x80, 0x82, 0x83, 0x9E}


def custom_files():
    """{animation ID: (folder, prefix)} of the repo's custom animations, from their installer"""
    with open(os.path.join(ANIMS_DIR, 'BattleAnims.event')) as f:
        text = f.read()
    ids = {name: int(value, 16) for name, value in re.findall(r'#define (BANIM_\w+)\s+(0x[0-9A-Fa-f]+)', text)}
    out = {}
    for path, name in re.findall(r'#include "([\w/]+)\.event"\s*\nPUSH\s*\nBanimEntry\((BANIM_\w+)\)', text):
        folder, prefix = os.path.split(path)
        out[ids[name]] = (folder, prefix)
    return out


def source_of(anim_id):
    return vanilla(anim_id) if anim_id <= 0xC9 else custom(*custom_files()[anim_id])


def motion_of(anim_id, plant, moving, eye):
    """A row of MORE as a motion"""
    def beats(stand):
        args = {'shadow_top': 12, 'outline_moves': False}
        first = plant
        if first is None:  # no shadow: only the very bottom stays (the Draco Zombie's neck)
            first = max(y for _, y in stand) - 1
        blink = None
        if eye:
            x, y = eye[0], eye[1]
            if len(eye) == 3:
                blink = {(x - 1, y): 15, (x, y): 15}
            else:
                around = collections.Counter(stand.get((x + i, y + j)) for i in (-2, -1, 1) for j in (-1, 0, 1, 2))
                skins = [c for c, _ in around.most_common() if c in (2, 3, 4)]
                blink = shut(x, y, skin=3 if 3 in skins or not skins else skins[0])
            blink = {spot: colour for spot, colour in blink.items() if spot in stand}
        if anim_id in ROBED:
            args.update(backfill=True, outline_moves=True)
        still = (L, 12) if anim_id == 0x9F else None
        return bob(first, moving, blink=blink, still=still, **args)(stand)

    return beats


IDLES += tuple(('Anim%02X' % i, source_of(i), motion_of(i, plant, moving, eye), CUSTOM if i > 0xC9 else None)
               for i, plant, moving, eye in MORE)


def far(anim_id):
    """The stance a lance takes when the foe is further away, where it differs from the standing one"""
    def source(rom):
        return {STAND_MODES[0]: vanilla(anim_id)(rom)[STAND_MODES[-1]]}

    source.palette = vanilla(anim_id).palette
    return source


IDLES += (
    ('Anim01Far', far(0x01), bob(10, ((-99, -12),), outline_moves=False, blink=shut(2, -15)), None),
    ('Anim05Far', far(0x05), bob(8, outline_moves=False, blink=shut(7, -29)), None),
    ('Anim4FFar', far(0x4F), bob(8, outline_moves=False), None),
)


def unique(beats):
    """The loop's drawings, in the order they first appear"""
    drawings = []
    for drawing in beats:
        if drawing not in drawings:
            drawings.append(drawing)
    return drawings


def colours(pal):
    """The player palette (the first 16 colours) as 8-bit RGB"""
    return [tuple((v >> s & 31) * 255 // 31 for s in (0, 5, 10)) for v in struct.unpack_from('<16H', pal)]


def stamp(drawings):
    """Changes when the generated drawings do, so that painted PNGs are not laid over different frames"""
    return hashlib.sha1(repr([sorted(d.items()) for d in drawings]).encode()).hexdigest()[:12]


def export(name, beats, rgb):
    """Writes the idle's drawings as indexed PNGs, all on one canvas, and frames.txt (where the canvas lies)"""
    from PIL import Image

    drawings = unique(beats)
    x0 = min(x for d in drawings for x, _ in d) - MARGIN
    y0 = min(y for d in drawings for _, y in d) - MARGIN
    size = (max(x for d in drawings for x, _ in d) + MARGIN + 1 - x0,
            max(y for d in drawings for _, y in d) + MARGIN + 1 - y0)
    folder = os.path.join(FRAMES_DIR, name)
    if os.path.exists(folder):
        sys.exit('%s exists: move it away first, so that painted frames are not lost' % folder)
    os.makedirs(folder)
    for i, drawing in enumerate(drawings):
        image = Image.new('P', size, 0)
        image.putpalette([v for colour in rgb for v in colour])
        for (x, y), colour in drawing.items():
            image.putpixel((x - x0, y - y0), colour)
        image.save(os.path.join(folder, '%02d.png' % i), transparency=0)
    with open(os.path.join(folder, 'frames.txt'), 'w') as f:
        f.write('# canvas left, canvas top, generated drawings (do not edit)\n%d %d %s\n' % (x0, y0, stamp(drawings)))


def read_png(path, x0, y0, rgb):
    """A painted frame as {(x, y): colour}; colour 0 and transparent pixels are empty"""
    from PIL import Image

    image = Image.open(path)
    # An untouched palette keeps its indices (two of its entries may hold the same colour)
    indexed = image.mode == 'P' and image.getpalette()[:48] == [v for colour in rgb for v in colour]
    if not indexed:
        image = image.convert('RGBA')
    pixels = {}
    for y in range(image.height):
        for x in range(image.width):
            value = image.getpixel((x, y))
            if not indexed:
                if value[3] < 128 or value[:3] == rgb[0]:
                    value = 0
                elif value[:3] in rgb:
                    value = rgb.index(value[:3], 1)
                else:
                    sys.exit('%s: the colour %s at %d,%d is not one of the sprite\'s 16' % (path, value[:3], x, y))
            if value >= 16:
                sys.exit('%s: the colour at %d,%d is not one of the sprite\'s 16' % (path, x, y))
            if value:
                pixels[(x0 + x, y0 + y)] = value
    return pixels


def painted(name, beats, rgb):
    """The beats with the drawings of Tools/banim/idle_frames/NAME, if there is such a folder"""
    folder = os.path.join(FRAMES_DIR, name)
    if not os.path.isdir(folder):
        return beats
    drawings = unique(beats)
    with open(os.path.join(folder, 'frames.txt')) as f:
        x0, y0, made_from = f.read().split('\n')[1].split()
    if made_from != stamp(drawings):
        sys.exit('%s: the script now draws %s differently. Move the folder away, --export %s again and repeat the edits'
                 % (folder, name, name))
    painted_drawings = [read_png(os.path.join(folder, '%02d.png' % i), int(x0), int(y0), rgb)
                        for i in range(len(drawings))]
    return [painted_drawings[drawings.index(drawing)] for drawing in beats]


def build_idle(name, beats, files, ea):
    """Adds an idle's sheets, OBJ lists and beat table to files and ea; returns (drawings, sheets)."""
    prefix = '%sIdle' % name
    low = re.sub(r'(?<!^)(?=[A-Z])', '_', name).lower()
    drawings = unique(beats)
    origin_x = min(x for d in drawings for x, _ in d)
    origin_y = min(y for d in drawings for _, y in d)
    objs = cover({((x - origin_x) // 8, (y - origin_y) // 8) for d in drawings for x, y in d})

    sheets, used, obj_lists, sheet_of = [], None, [], []
    for i, drawing in enumerate(drawings):
        spots = place(used, objs) if sheets else None
        if spots is None:
            sheets.append(bytearray(R.SHEET_BYTES))
            used = set()
            spots = place(used, objs)
            assert spots is not None, name
        sheet_of.append(len(sheets))
        right = left = b''
        for k, (tx, ty, w, h) in enumerate(objs):
            u0, v0 = spots[k]
            x0, y0 = origin_x + 8 * tx, origin_y + 8 * ty
            for v in range(8 * h):
                for u in range(8 * w):
                    colour = drawing.get((x0 + u, y0 + v), 0)
                    byte = ((u0 + u // 8) + (v0 + v // 8) * SHEET_W) * 32 + (v % 8) * 4 + (u % 8) // 2
                    sheets[-1][byte] |= colour << (4 * (u & 1))
            shape, size = SHAPES[(w, h)]
            tile = u0 + v0 * SHEET_W
            right += struct.pack('<HHHhhH', shape << 14, size << 14, tile, x0, y0, 0)
            left += struct.pack('<HHHhhH', shape << 14, size << 14 | 0x1000, tile, -x0 - 8 * w, y0, 0)
        obj_lists.append((left + END_OAM, right + END_OAM))

    for i, s in enumerate(sheets, 1):
        files['%s_sheet_%d.lz' % (low, i)] = lz77_compress_optimal(bytes(s))
        ea += ['ALIGN 4', '%s_Sheet%d:' % (prefix, i), '#incbin "%s_sheet_%d.lz"' % (low, i)]
    for i, (left, right) in enumerate(obj_lists):
        for side, data in (('l', left), ('r', right)):
            files['%s_oam_%d_%s.bin' % (low, i, side)] = data
            # The word before each list finds its idle's beats from a frame that already draws it
            ea += ['ALIGN 4', 'POIN %s_Beats' % prefix, '%s_Oam%d%s:' % (prefix, i, side.upper()),
                   '#incbin "%s_oam_%d_%s.bin"' % (low, i, side)]

    ea += ['// struct IdleLoop: beat count, then each beat (sheet, left OBJs, right OBJs)', 'ALIGN 4',
           '%s_Beats:' % prefix, 'WORD %d' % len(beats)]
    for drawing in beats:
        i = drawings.index(drawing)
        ea.append('POIN %s_Sheet%d %s_Oam%dL %s_Oam%dR' % (prefix, sheet_of[i], prefix, i, prefix, i))
    return len(drawings), len(sheets)


def main():
    args, exports = sys.argv[1:], []
    if '--export' in args:
        args, exports = args[:args.index('--export')], args[args.index('--export') + 1:]
        unknown = set(exports) - {row[0] for row in IDLES}
        if unknown or not exports:
            sys.exit('--export takes names from IDLES; unknown: %s' % ', '.join(sorted(unknown)))
    rom_path = args[0] if args else 'fe8.gba'
    out_dir = args[1] if len(args) > 1 else os.path.join('Kernel', 'Wizardry', 'IdleBattleAnims', 'Data')
    with open(rom_path, 'rb') as f:
        rom = f.read()

    files = {}
    ea = ['// Generated by Tools/banim/idle_anims.py. Do not edit.', '']
    table = ['// struct IdleBattleAnim: the standing frame the idle replaces (sheet, OBJ list offset and key), its beats. A null',
             '// sheet ends the list', 'ALIGN 4', 'gIdleBattleAnims:']
    # Every animation's standing frames: the same picture can stand in several (a second weapon, the far-away stance)
    stances = []
    for anim_id in list(range(1, 0xCA)) + sorted(custom_files()):
        try:
            modes = source_of(anim_id)(rom)
        except (AssertionError, ValueError, IndexError, struct.error):
            continue  # vanilla's unused and odd ones
        stances += [(anim_id > 0xC9,) + mode for mode in modes.values()]

    claimed = {}
    custom_entries = []
    for name, source, motion, needs in IDLES:
        modes = source(rom)
        stand = modes[STAND_MODES[0]][2]
        entries = []
        for is_custom, line, off, pixels, key in stances:
            if pixels != stand:
                continue
            if (line, off, key) in claimed:
                assert claimed[line, off, key][1] == stand, ('cannot tell apart', name, claimed[line, off, key][0])
                continue
            claimed[line, off, key] = name, stand
            entry = '%s; WORD 0x%X 0x%08X; POIN %sIdle_Beats' % (line, off, key, name)
            if is_custom and not needs:
                custom_entries.append(entry)
            else:
                entries.append(entry)
        part = []
        before = sum(len(d) for d in files.values())
        beats = motion(stand)
        rgb = colours(source.palette(rom))
        if name in exports:
            export(name, beats, rgb)
        beats = painted(name, beats, rgb)
        drawings, sheets = build_idle(name, beats, files, part)
        for symbol in ((needs,) if needs else ()) + ((THIRD_TIER,) if name in THIRD_TIER_IDLES else ()):
            part = ['#ifdef %s' % symbol] + part + ['#endif']
            entries = ['#ifdef %s' % symbol] + entries + ['#endif']
        ea += part + ['']
        table += entries
        print('%s: %d drawings on %d sheets; %d bytes in the ROM' % (
            name, drawings, sheets, sum(len(d) for d in files.values()) - before + 16 + 12 * len(beats)))
    if custom_entries:
        table += ['#ifdef %s' % CUSTOM] + custom_entries + ['#endif']
    ea = ea[:2] + ['ALIGN 4', 'gIdleDrawingsStart:'] + ea[2:] + ['gIdleDrawingsEnd:', '']
    files['IdleBattleAnimData.event'] = ('\n'.join(ea + table + ['WORD 0 0 0 0']) + '\n').encode('ascii')

    os.makedirs(out_dir, exist_ok=True)
    for old in os.listdir(out_dir):
        if old.endswith(('.lz', '.bin')) and old not in files:
            os.remove(os.path.join(out_dir, old))
    for name, data in files.items():
        with open(os.path.join(out_dir, name), 'wb') as f:
            f.write(data)


if __name__ == '__main__':
    main()
