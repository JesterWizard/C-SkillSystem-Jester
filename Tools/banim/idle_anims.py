#!/usr/bin/env python3
"""Make the data of the idle battle animations (Documentation/Features/IdleBattleAnims.md).

Usage:
  python3 Tools/banim/idle_anims.py [ROM] [OUT_DIR]

ROM is a clean FE8U ROM (default fe8.gba); OUT_DIR defaults to Kernel/Wizardry/IdleBattleAnims/Data.

Each idle's drawings are made here from an animation's standing frame by moving its pixels one pixel up or down: no new
colours are drawn (a blink paints the eye with the face's skin colour and a lid line). The frame comes from the clean
ROM, or for a custom animation from its files in Contents/BattleAnims. The motion is one of:
  lord_beats   the head, chest, sword and cape move one after the other (Eirika's Lord)
  bob          everything above the feet moves as one piece (the others; see IDLES for each sprite's numbers)

The output is the drawings' sprite sheets, their OBJ lists for both sides, the beats of each loop and the list of idles
that Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c reads while a unit stands in battle.
"""
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gallery'))

import rom_extract as R  # noqa: E402
from banimpack import huff_unpack, lz77_compress_optimal  # noqa: E402

ANIMS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Contents', 'BattleAnims')
STAND_MODES = (8, 9, 10)  # standing, and standing when the foe is further away
# The chest's height on each beat of the loop (negative is up). In the Lord's idle the head moves with it (moving it
# apart stretches the neck), the sword follows one beat later and the cape two; the hips and knees only move down
CHEST = (0, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 0)
BLINK_BEAT = 5
SKIN = 3
# The Lord's eye and the colours it can have
EYE = ((2, -14), (3, -14))
OUTLINE_AND_EYE = (15, 5)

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


def part_of(x, y):
    if y >= 11:
        return 'ground'
    if x <= -7 or (x <= -4 and y >= -4):
        return 'sword'
    if x >= 9 and y >= -5:
        return 'cape'
    return 'body'


def pose(stand, head, chest, hips, sword, cape, blink):
    """The standing frame with each part moved down by its own offset. Where a part moves away from the one under it,
    its edge row repeats; the ground (shadow and feet) stays."""
    parts = {name: {} for name in ('ground', 'sword', 'cape', 'body')}
    for (x, y), v in stand.items():
        parts[part_of(x, y)][(x, y)] = v

    def off(y):
        if y <= -11:
            return head
        if y <= -5:
            return chest
        return hips if y <= 6 else 0

    body = {}
    for row in sorted({y for _, y in parts['body']}, reverse=True):  # bottom up: upper rows overwrite lower ones
        for (x, y), v in parts['body'].items():
            if y == row:
                body[(x, y + off(y))] = v
    for row in (-11, -5, 6):
        if off(row) < off(row + 1):
            for (x, y), v in parts['body'].items():
                if y == row:
                    body.setdefault((x, y + off(row) + 1), v)

    out = dict(parts['ground'])
    out.update({(x, y + cape): v for (x, y), v in parts['cape'].items()})
    out.update(body)
    out.update({(x, y + sword): v for (x, y), v in parts['sword'].items()})
    if blink:
        for x, y in EYE:
            assert out[(x, y + head)] in OUTLINE_AND_EYE
            out[(x, y + head)] = SKIN
    return out


def lord_beats(stand):
    n = len(CHEST)
    out = []
    for k in range(n):
        chest = CHEST[k]
        out.append(pose(stand, chest, chest, max(chest, 0), CHEST[(k - 1) % n], CHEST[(k - 2) % n], k == BLINK_BEAT))
    return out


def bob(plant, moving=(), shadow_top=12, outline_moves=True, blink=None):
    """Motion: everything moves up and sinks as one piece over planted feet, so nothing moves against anything else and
    no gap can open.

    plant       the first row that stays on the ground (feet and shadow)
    moving      (first x, last x) columns where something reaches below that row and still moves (a blade, a tail)
    shadow_top  in those columns, dark pixels from this row down are the shadow's: they stay
    outline_moves  whether those dark pixels also move (they are the thing's outline as well)
    blink       {(x, y): colour} painted over the standing frame for the blink
    """
    def beats(stand):
        low = max(y for _, y in stand)
        shadow = collections.Counter(v for (x, y), v in stand.items() if y >= low - 2).most_common(1)[0][0]
        ground, body = {}, {}
        for (x, y), v in stand.items():
            if y < plant:
                body[(x, y)] = v
            elif not any(first <= x <= last for first, last in moving):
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
        out = {}
        for mode in STAND_MODES:
            first = struct.unpack_from('<I', rom, modes_p - R.ROM_BASE + 4 * mode)[0] // 4
            assert words[first] >> 24 == 0x86
            sheet, off = words[first + 1], words[first + 2]
            out[mode] = ('WORD 0x%08X' % sheet, off, frame(R.read_sheet(rom, sheet), oam, off))
        return out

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
            out[mode] = ('POIN %s_Sheet%d' % (prefix, number), off, frame(sheet, oam, off))
        return out

    return source


CUSTOM = 'CONFIG_CUSTOM_BATTLE_ANIMS'

# name, source, motion, the symbol its data needs in the build
IDLES = (
    ('EirikaLord', vanilla(0x03), lord_beats, None),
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
    ('Lyon', vanilla(0x9D), bob(10, blink=shut(1, -15)), None),
    ('TanaPegasus', custom('Tana', 'TanaLance'),
     bob(8, ((22, 99),), shadow_top=11, blink=shut(5, -23)), CUSTOM),
    ('TanaWyvern', vanilla(0x62), bob(9, ((52, 99),), shadow_top=11), None),
    ('TanaFalco', vanilla(0x69), bob(9, blink={(-5, -20): 14}), None),
    ('Myrrh', vanilla(0xC7), bob(11, blink={(0, -18): 2, (1, -18): 2, (0, -17): 15, (1, -17): 15}), None),
    ('Larachel', custom('LArachel/Troubadour', 'LArachelTroubadourStaff'),
     bob(8, blink=shut(3, -24, line=3, skin=6)), CUSTOM),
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


def build_idle(name, beats, files, ea):
    """Adds an idle's sheets, OBJ lists and beat table to files and ea; returns (drawings, sheets)."""
    prefix = '%sIdle' % name
    low = re.sub(r'(?<!^)(?=[A-Z])', '_', name).lower()
    drawings = []
    for drawing in beats:
        if drawing not in drawings:
            drawings.append(drawing)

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
            ea += ['ALIGN 4', '%s_Oam%d%s:' % (prefix, i, side.upper()), '#incbin "%s_oam_%d_%s.bin"' % (low, i, side)]

    ea += ['// struct IdleBeat: sheet, left OBJs, right OBJs', 'ALIGN 4', '%s_Beats:' % prefix]
    for drawing in beats:
        i = drawings.index(drawing)
        ea.append('POIN %s_Sheet%d %s_Oam%dL %s_Oam%dR' % (prefix, sheet_of[i], prefix, i, prefix, i))
    return len(drawings), len(sheets)


def main():
    rom_path = sys.argv[1] if len(sys.argv) > 1 else 'fe8.gba'
    out_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join('Kernel', 'Wizardry', 'IdleBattleAnims', 'Data')
    with open(rom_path, 'rb') as f:
        rom = f.read()

    files = {}
    ea = ['// Generated by Tools/banim/idle_anims.py. Do not edit.', '']
    table = ['// struct IdleBattleAnim: the standing frame the idle replaces (sheet, OBJ list offset), its beats. A null',
             '// sheet ends the list', 'ALIGN 4', 'gIdleBattleAnims:']
    for name, source, motion, needs in IDLES:
        modes = source(rom)
        stand_line, stand_off, stand = modes[STAND_MODES[0]]
        # The other standing modes get the idle too where they show the same picture
        entries = []
        for line, off, pixels in modes.values():
            entry = '%s; WORD 0x%X; POIN %sIdle_Beats' % (line, off, name)
            if pixels == stand and entry not in entries:
                entries.append(entry)
        part = []
        before = sum(len(d) for d in files.values())
        drawings, sheets = build_idle(name, motion(stand), files, part)
        if needs:
            part = ['#ifdef %s' % needs] + part + ['#endif']
            entries = ['#ifdef %s' % needs] + entries + ['#endif']
        ea += part + ['']
        table += entries
        print('%s: %d drawings on %d sheets; %d bytes in the ROM' % (
            name, drawings, sheets, sum(len(d) for d in files.values()) - before + 12 + 12 * len(CHEST)))
    files['IdleBattleAnimData.event'] = ('\n'.join(ea + table + ['WORD 0 0 0']) + '\n').encode('ascii')

    os.makedirs(out_dir, exist_ok=True)
    for old in os.listdir(out_dir):
        if old.endswith(('.lz', '.bin')) and old not in files:
            os.remove(os.path.join(out_dir, old))
    for name, data in files.items():
        with open(os.path.join(out_dir, name), 'wb') as f:
            f.write(data)


if __name__ == '__main__':
    main()
