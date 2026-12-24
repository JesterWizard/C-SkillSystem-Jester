#!/usr/bin/env python3
"""Make the data of Eirika's idle battle animations (Documentation/Features/IdleBattleAnims.md).

Usage:
  python3 Tools/banim/eirika_idle.py [ROM] [OUT_DIR]

ROM is a clean FE8U ROM (default fe8.gba); OUT_DIR defaults to Kernel/Wizardry/IdleBattleAnims/Data.

Each idle's drawings are made here from an animation's standing frame by moving its parts one pixel: no new colours are
drawn (the Lord's blink paints the eye in the face's skin colour). The idles:
  Lord         vanilla's Eirika Lord sword animation (ID 0x03, lorf_sw1), read from ROM
  Master Lord  her custom sword animation (Contents/BattleAnims/Eirika/MasterLord)

The output is the drawings' sprite sheets, their OBJ lists for both sides, the beats of each loop and the list of idles
that Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c reads while a unit stands in battle.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gallery'))

import rom_extract as R  # noqa: E402
from banimpack import huff_unpack, lz77_compress_optimal  # noqa: E402

SOURCE_ID = 0x03
STAND_MODE = 8
# The chest's height on each beat of the loop (negative is up). The head moves with it (moving it apart stretches the
# neck), the sword follows one beat later and the cape two; the hips and knees only move down, with the chest.
CHEST = (0, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 0)
# The Great Lord's own wave: its turns are evenly spaced, so with the lower body a beat behind, no drawing is held for
# more than two beats
MASTER_LORD_CHEST = (0, -1, -1, -1, 0, 0, 0, 1, 1, 1, 0, 0)
BLINK_BEAT = 5
EYE = ((2, -14), (3, -14))
SKIN = 3
OUTLINE_AND_EYE = (15, 5)
SHADOW = 8  # the Great Lord's shadow and outline

# A drawing is cut into four OBJs covering 40x40 pixels: (x, y, width, height, attr0 shape, attr1 size)
CELL_X, CELL_Y, CELL = -20, -22, 40
OBJS = ((0, 0, 32, 32, 0, 2), (32, 0, 8, 32, 2, 1), (0, 32, 32, 8, 1, 1), (32, 32, 8, 8, 0, 0))
CELLS_PER_SHEET = 6  # 5x5 tiles each, side by side on a 32x8-tile sheet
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


def master_lord_part(x, y, colour):
    if y >= 8:
        # The blade's tip moves with the hand that holds it. The shadow beside it, in the outline's colour, stays
        return 'waist' if x >= 7 and colour != SHADOW else 'ground'
    if y <= -6 and x > -12:
        return 'head'
    return 'waist'  # with the hilt, the arms and the whole blade, so the sword never bends


def master_lord_beats(stand):
    """Head and shoulders lead and everything from the chest down follows a beat later, so each rise and fall takes two
    small steps. Where two parts move apart, the edge row of the lower one repeats, so no gap opens in the outline. No
    blink: the sprite has no drawn eyes."""
    chest = MASTER_LORD_CHEST
    n = len(chest)
    parts = {name: {} for name in ('ground', 'waist', 'head')}
    for (x, y), v in stand.items():
        parts[master_lord_part(x, y, v)][(x, y)] = v

    out = []
    for k in range(n):
        offsets = {'ground': 0, 'waist': chest[(k - 1) % n], 'head': chest[k]}
        drawing = {}
        for name, pixels in parts.items():  # the upper parts are drawn over the lower ones
            drawing.update({(x, y + offsets[name]): v for (x, y), v in pixels.items()})
        for upper, lower in (('head', 'waist'), ('waist', 'ground')):
            if offsets[upper] >= offsets[lower]:
                continue
            for (x, y), v in parts[lower].items():
                gap = (x, y + offsets[lower] - 1)
                if (x, y - 1) in parts[upper] and gap not in drawing:
                    drawing[gap] = v
        out.append(drawing)
    return out


def lord_source(rom):
    """(the standing frame, the standing sheet's event line)"""
    modes_p, script_p, oam_r_p = R.read_entry(rom, SOURCE_ID)[:3]
    raw = R.lz77_decompress(rom, script_p - R.ROM_BASE)
    words = struct.unpack('<%dI' % (len(raw) // 4), raw)
    first = struct.unpack_from('<I', rom, modes_p - R.ROM_BASE + 4 * STAND_MODE)[0] // 4
    assert words[first] >> 24 == 0x86
    stand_sheet, stand_oam = words[first + 1], words[first + 2]
    assert stand_oam == 0  # IdleBattleAnims.c tells the standing frame by it
    stand = frame(R.read_sheet(rom, stand_sheet), R.lz77_decompress(rom, oam_r_p - R.ROM_BASE), stand_oam)
    return stand, 'WORD 0x%08X' % stand_sheet


def master_lord_source(rom):
    """The same from the repo's custom animation, whose standing frame is at the start of its first sheet and OAM"""
    base = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Contents', 'BattleAnims', 'Eirika',
                        'MasterLord', 'EirikaMasterLordSword_')

    def load(name):
        with open(base + name, 'rb') as f:
            return f.read()

    sheet = huff_unpack(load('trees.bin'), load('sheet_1.huff'))
    stand = frame(sheet, R.lz77_decompress(load('oam_r.lz'), 0), 0)
    return stand, 'POIN EirikaMasterLordSword_Sheet1'


# name, source, beats, the symbol its data needs in the build
IDLES = (('Lord', lord_source, lord_beats, None),
         ('MasterLord', master_lord_source, master_lord_beats, 'CONFIG_CUSTOM_BATTLE_ANIMS'))


def build_idle(name, beats, files, ea):
    """Adds an idle's sheets, OBJ lists and beat table to files and ea; returns (drawings, sheets)."""
    prefix = 'Eirika%sIdle' % name
    low = {'Lord': 'lord', 'MasterLord': 'master_lord'}[name]
    drawings = []
    for drawing in beats:
        if drawing not in drawings:
            drawings.append(drawing)

    sheets = [bytearray(R.SHEET_BYTES) for _ in range((len(drawings) + CELLS_PER_SHEET - 1) // CELLS_PER_SHEET)]
    obj_lists = []
    for i, drawing in enumerate(drawings):
        sheet, cell = divmod(i, CELLS_PER_SHEET)
        column = cell * CELL // 8
        for (x, y), v in drawing.items():
            u, w = x - CELL_X, y - CELL_Y
            assert 0 <= u < CELL and 0 <= w < CELL, (x, y)
            byte = (column + u // 8 + (w // 8) * 32) * 32 + (w % 8) * 4 + (u % 8) // 2
            sheets[sheet][byte] |= v << (4 * (u & 1))
        right = left = b''
        for dx, dy, width, _height, shape, size in OBJS:
            tile = column + dx // 8 + (dy // 8) * 32
            right += struct.pack('<HHHhhH', shape << 14, size << 14, tile, CELL_X + dx, CELL_Y + dy, 0)
            left += struct.pack('<HHHhhH', shape << 14, size << 14 | 0x1000, tile,
                                -(CELL_X + dx) - width, CELL_Y + dy, 0)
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
        ea.append('POIN %s_Sheet%d %s_Oam%dL %s_Oam%dR' % (prefix, i // CELLS_PER_SHEET + 1, prefix, i, prefix, i))
    return len(drawings), len(sheets)


def main():
    rom_path = sys.argv[1] if len(sys.argv) > 1 else 'fe8.gba'
    out_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join('Kernel', 'Wizardry', 'IdleBattleAnims', 'Data')
    with open(rom_path, 'rb') as f:
        rom = f.read()

    files = {}
    ea = ['// Generated by Tools/banim/eirika_idle.py. Do not edit.', '']
    table = ['// struct IdleBattleAnim: the standing sheet the idle replaces, its beats. A null sheet ends the list',
             'ALIGN 4', 'gIdleBattleAnims:']
    for name, source, beats, needs in IDLES:
        stand, stand_line = source(rom)
        part, entry = [], [stand_line, 'POIN Eirika%sIdle_Beats' % name]
        before = sum(len(d) for d in files.values())
        drawings, sheets = build_idle(name, beats(stand), files, part)
        if needs:
            part = ['#ifdef %s' % needs] + part + ['#endif']
            entry = ['#ifdef %s' % needs] + entry + ['#endif']
        ea += part + ['']
        table += entry
        print('%s: %d drawings on %d sheets; %d bytes in the ROM' % (
            name, drawings, sheets, sum(len(d) for d in files.values()) - before + 8 + 12 * len(CHEST)))
    files['IdleBattleAnimData.event'] = ('\n'.join(ea + table + ['WORD 0 0']) + '\n').encode('ascii')

    os.makedirs(out_dir, exist_ok=True)
    for name, data in files.items():
        with open(os.path.join(out_dir, name), 'wb') as f:
            f.write(data)


if __name__ == '__main__':
    main()
