#!/usr/bin/env python3
"""Make the data of Eirika's Lord idle battle animation (Documentation/Features/IdleBattleAnims.md).

Usage:
  python3 Tools/banim/eirika_idle.py [ROM] [OUT_DIR]

ROM is a clean FE8U ROM (default fe8.gba); OUT_DIR defaults to Kernel/Wizardry/IdleBattleAnims/Data.

The idle's drawings are made here from the standing frame of vanilla's Eirika Lord sword animation (ID 0x03,
lorf_sw1) by moving its parts one pixel: no new colours are drawn (the blink paints the eye in the face's skin colour).
The output is the drawings' sprite sheets, their OBJ lists for both sides, and the table of the loop's beats that
Kernel/Wizardry/IdleBattleAnims/Source/IdleBattleAnims.c reads while she stands in battle.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gallery'))

import rom_extract as R  # noqa: E402
from banimpack import lz77_compress_optimal  # noqa: E402

SOURCE_ID = 0x03
STAND_MODE = 8
# The chest's height on each beat of the loop (negative is up). The head moves with it (moving it apart stretches the
# neck), the sword follows one beat later and the cape two; the hips and knees only move down, with the chest.
CHEST = (0, -1, -1, -1, -1, 0, 0, 1, 1, 1, 1, 0)
BLINK_BEAT = 5
EYE = ((2, -14), (3, -14))
SKIN = 3
OUTLINE_AND_EYE = (15, 5)

# A drawing is cut into four OBJs covering 40x40 pixels: (x, y, width, height, attr0 shape, attr1 size)
CELL_X, CELL_Y, CELL = -20, -24, 40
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


def idle_beats(stand):
    n = len(CHEST)
    out = []
    for k in range(n):
        chest = CHEST[k]
        out.append(pose(stand, chest, chest, max(chest, 0), CHEST[(k - 1) % n], CHEST[(k - 2) % n], k == BLINK_BEAT))
    return out


def main():
    rom_path = sys.argv[1] if len(sys.argv) > 1 else 'fe8.gba'
    out_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join('Kernel', 'Wizardry', 'IdleBattleAnims', 'Data')
    with open(rom_path, 'rb') as f:
        rom = f.read()

    modes_p, script_p, oam_r_p = R.read_entry(rom, SOURCE_ID)[:3]
    raw = R.lz77_decompress(rom, script_p - R.ROM_BASE)
    words = struct.unpack('<%dI' % (len(raw) // 4), raw)
    oam = R.lz77_decompress(rom, oam_r_p - R.ROM_BASE)
    first = struct.unpack_from('<I', rom, modes_p - R.ROM_BASE + 4 * STAND_MODE)[0] // 4
    assert words[first] >> 24 == 0x86
    stand_sheet, stand_oam = words[first + 1], words[first + 2]
    assert stand_oam == 0  # IdleBattleAnims.c tells the standing frame by it
    stand = frame(R.read_sheet(rom, stand_sheet), oam, stand_oam)

    beats = idle_beats(stand)
    drawings = []
    for drawing in beats:
        if drawing not in drawings:
            drawings.append(drawing)

    sheets = [bytearray(R.SHEET_BYTES) for _ in range((len(drawings) + CELLS_PER_SHEET - 1) // CELLS_PER_SHEET)]
    obj_lists = {}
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
        obj_lists[i] = (left + END_OAM, right + END_OAM)

    files = {'sheet_%d.lz' % i: lz77_compress_optimal(bytes(s)) for i, s in enumerate(sheets, 1)}
    for i, (left, right) in obj_lists.items():
        files['oam_%d_l.bin' % i] = left
        files['oam_%d_r.bin' % i] = right

    ea = ['// Generated by Tools/banim/eirika_idle.py from vanilla animation 0x%02X. Do not edit.' % SOURCE_ID, '']
    for i in range(1, len(sheets) + 1):
        ea += ['ALIGN 4', 'EirikaIdle_Sheet%d:' % i, '#incbin "sheet_%d.lz"' % i]
    for i in obj_lists:
        for side in 'lr':
            ea += ['ALIGN 4', 'EirikaIdle_Oam%d%s:' % (i, side.upper()), '#incbin "oam_%d_%s.bin"' % (i, side)]
    ea += ['', '// Vanilla\'s standing sheet: the frame the idle replaces', 'ALIGN 4', 'gpEirikaIdleStandSheet:',
           'WORD 0x%08X' % stand_sheet, '', '// struct EirikaIdleBeat: sheet, left OBJs, right OBJs', 'ALIGN 4',
           'gEirikaIdleBeats:']
    for drawing in beats:
        i = drawings.index(drawing)
        ea.append('POIN EirikaIdle_Sheet%d EirikaIdle_Oam%dL EirikaIdle_Oam%dR' % (i // CELLS_PER_SHEET + 1, i, i))
    files['EirikaIdleData.event'] = ('\n'.join(ea) + '\n').encode('ascii')

    os.makedirs(out_dir, exist_ok=True)
    for name, data in files.items():
        with open(os.path.join(out_dir, name), 'wb') as f:
            f.write(data)
    size = sum(len(d) for n, d in files.items() if not n.endswith('.event')) + 4 + 12 * len(beats)
    print('%d drawings on %d sheets, %d beats; %d bytes in the ROM' % (len(drawings), len(sheets), len(beats), size))


if __name__ == '__main__':
    main()
