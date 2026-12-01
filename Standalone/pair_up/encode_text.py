#!/usr/bin/env python3
"""Huffman-encode a help text for clean FE8U, with the ROM's own text tree (Standalone/pair_up).

    python3 encode_text.py fe8.gba "Pair Up with an adjacent ally.[N]Gain 30 percent of their stats.[.][X]"

Prints EA `BYTE` lines for Text.event. Codes: [N] new line, [.] (0x1F) a no-op character, [X] end.
Vanilla's tree only has some character pairs, so a text may not encode: the script says so, and a small
rewording (or a [.] in the right place) usually fixes it. The script checks that the bytes decode back.
"""
import struct
import sys

MSG_HUFFMAN_TABLE = 0x15A72C       # gMsgHuffmanTable
MSG_HUFFMAN_ROOT_PTR = 0x15D488    # gMsgHuffmanTableRoot


def load_tree(rom):
    u32 = lambda a: struct.unpack_from('<I', rom, a)[0]
    root = u32(u32(MSG_HUFFMAN_ROOT_PTR) - 0x08000000)
    codes = {}

    def walk(node, path):
        if node & 0x80000000:
            codes.setdefault(node & 0xFFFF, path)
            return
        walk(u32(MSG_HUFFMAN_TABLE + 4 * (node & 0xFFFF)), path + '0')
        walk(u32(MSG_HUFFMAN_TABLE + 4 * (node >> 16)), path + '1')

    walk(root, '')
    return root, codes, u32


def decode(rom, buf):
    root, _, u32 = load_tree(rom)
    out, p, bit = [], 0, 0
    while True:
        node = root
        while not node & 0x80000000:
            b = (buf[p] >> bit) & 1
            bit += 1
            if bit == 8:
                bit, p = 0, p + 1
            node = u32(MSG_HUFFMAN_TABLE + 4 * ((node >> 16) if b else (node & 0xFFFF)))
        lo, hi = node & 0xFF, (node >> 8) & 0xFF
        out.append(lo)
        if lo == 0:
            return bytes(out)
        if hi:
            out.append(hi)


def to_raw(text):
    return text.replace('[N]', '\x01').replace('[.]', '\x1f').replace('[X]', '\x00').encode('ascii')


def encode(rom, raw):
    _, codes, _ = load_tree(rom)
    n, inf = len(raw), 1 << 30
    best, choice = [inf] * (n + 1), [None] * (n + 1)
    best[n] = 0
    for i in range(n - 1, -1, -1):
        if raw[i] in codes and best[i + 1] < inf:
            best[i], choice[i] = len(codes[raw[i]]) + best[i + 1], (raw[i], 1)
        if i + 1 < n and raw[i] and raw[i + 1]:
            pair = raw[i] | (raw[i + 1] << 8)
            if pair in codes and best[i + 2] < inf and len(codes[pair]) + best[i + 2] < best[i]:
                best[i], choice[i] = len(codes[pair]) + best[i + 2], (pair, 2)
    if best[0] >= inf:
        return None
    bits, i = '', 0
    while i < n:
        sym, length = choice[i]
        bits += codes[sym]
        i += length
    return bytes(sum(int(c) << j for j, c in enumerate(bits[k:k + 8])) for k in range(0, len(bits), 8))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    rom = open(sys.argv[1], 'rb').read()
    raw = to_raw(sys.argv[2])
    if not raw.endswith(b'\x00'):
        sys.exit('the text must end with [X]')
    enc = encode(rom, raw)
    if enc is None or decode(rom, enc + b'\x00' * 8) != raw:
        sys.exit('vanilla\'s Huffman tree cannot encode this text; reword it slightly')
    for k in range(0, len(enc), 16):
        print('BYTE ' + ' '.join('$%02X' % b for b in enc[k:k + 16]))


if __name__ == '__main__':
    main()
