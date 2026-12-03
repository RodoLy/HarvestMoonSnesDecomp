#!/usr/bin/env python3
"""
player_pack.py — the player's sprites, out of your ROM and back in.

The native build can draw the player with other graphics (a "player pack",
e.g. a heroine instead of Jack): a PNG next to the program that replaces
the graphics of the player's 16x16 pieces (the native build reads it at
start: native/player_pack.c). This tool makes the sheets to draw on, from
YOUR ROM (nothing of the game is stored here), and turns them back into a
pack.

How the game draws the player (src/objects.c): each of its 259 animations
(table $81:D210, 3 bytes: sprite, flip) is a sprite of bank $86/$87, a list
of frames, and each frame a list of 16x16 pieces with an offset and a
palette. A piece's graphics are 4 tiles in ROM: bank $88 + (piece >> 8),
$8000 + $2000 x ((piece >> 6) & 3) + 32 x ($86:8000)[2 x (piece & 63)],
the bottom half $200 further. The player's own pieces use palette 4.

  python3 tools/player_pack.py frames --rom rom.sfc --out jack_frames.png
      every distinct frame the player has (about 470), drawn whole, in a
      grid of 96x96 cells, 16 to a row, in the game's colors. Draw the new
      character over them (same colors: the palette is shared with other
      people in the game; transparent = alpha 0 or the background color).
  python3 tools/player_pack.py pack --rom rom.sfc --frames edited.png --out heroine.png
      the edited frames back into pieces (a piece used by several frames
      takes the first frame where it was changed) -> heroine.png, the pack
      the native build loads (put it next to HarvestMoonNative).
  python3 tools/player_pack.py atlas --rom rom.sfc --out jack_pieces.png
      the pieces themselves, 32 to a row (the pack's own layout).
"""
import argparse
import sys

from PIL import Image, ImageDraw

ANIMS = 0x81D210
N_ANIMS = 259
PLAYER_PALETTE = 4
PALETTE_ROM = 0x14DE80          # file offset of the player's 16 colors (OBJ palette 4)
CELL = 96                       # a frame's cell in the frames sheet
ORIGIN = (48, 72)               # where the player's feet are in a cell
PER_ROW = 16
ATLAS_ROW = 32
BG = (64, 64, 96)               # the sheets' background, two shades (both = transparent)
BG2 = (76, 76, 112)


class Rom:
    def __init__(self, path):
        d = open(path, 'rb').read()
        if len(d) % 1024 == 512:
            d = d[512:]
        self.d = d

    def off(self, a):
        return (((a >> 16) & 0x7F) << 15) | (a & 0x7FFF)

    def b(self, a):
        return self.d[self.off(a)]

    def w(self, a):
        o = self.off(a)
        return self.d[o] | self.d[o + 1] << 8

    def palette(self):
        out = []
        for i in range(16):
            v = self.d[PALETTE_ROM + 2 * i] | self.d[PALETTE_ROM + 2 * i + 1] << 8
            r, g, b = (v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3
            out.append((r | r >> 5, g | g >> 5, b | b >> 5))
        return out

    def sprite_frames(self, s):
        if s >= 0x262:
            bank, e = 0x87, self.w(0x878080 + 2 * (s - 0x262))
        else:
            bank, e = 0x86, self.w(0x868080 + 2 * s)
        out, a = [], (bank << 16) | e
        for _ in range(64):
            p = self.w(a)
            if p == 0:
                break
            out.append((bank << 16) | p)
            a += 3
        return out

    def pieces(self, pl):
        sb = lambda v: v - 256 if v > 127 else v
        return [(self.w(pl + 1 + 5 * i), sb(self.b(pl + 3 + 5 * i)), sb(self.b(pl + 4 + 5 * i)), self.b(pl + 5 + 5 * i))
                for i in range(self.b(pl))]

    def piece_src(self, p):
        low, part = p & 63, p >> 6
        bank = 0x88 + (part >> 2)
        return (bank << 16) | (0x8000 + (part & 3) * 0x2000 + (self.w(0x868000 + 2 * low) & 0xFF) * 0x20)

    def piece_pixels(self, p):
        src, d = self.piece_src(p), self.d
        px = [[0] * 16 for _ in range(16)]
        for half in range(2):
            for tx in range(2):
                t = self.off(src + 0x200 * half + tx * 0x20)
                for y in range(8):
                    for x in range(8):
                        bit = 7 - x
                        px[half * 8 + y][tx * 8 + x] = (((d[t + y * 2] >> bit) & 1) | (((d[t + y * 2 + 1] >> bit) & 1) << 1) |
                                                        (((d[t + 16 + y * 2] >> bit) & 1) << 2) | (((d[t + 17 + y * 2] >> bit) & 1) << 3))
        return px


def player_frames(rom):
    """the distinct frames, in the animations' order: [(animation, pieces)]"""
    seen, out = set(), []
    for n in range(N_ANIMS):
        s = rom.w(ANIMS + 3 * n)
        for pl in rom.sprite_frames(s):
            ps = tuple(rom.pieces(pl))
            if ps not in seen and any((a & 7) == PLAYER_PALETTE for _, _, _, a in ps):
                seen.add(ps)
                out.append((n, ps))
    return out


def player_pieces(frames):
    """the player's own pieces (palette 4), sorted: the pack's order"""
    return sorted({p for _, ps in frames for p, _, _, a in ps if (a & 7) == PLAYER_PALETTE})


def place(ps):
    """each piece's top-left in a cell, and its flips"""
    for p, x, y, a in ps:
        yield p, ORIGIN[0] + x, ORIGIN[1] + y, bool(a & 0x10), bool(a & 0x20), a & 7


def cmd_frames(rom, out):
    frames = player_frames(rom)
    pal = rom.palette()
    rows = (len(frames) + PER_ROW - 1) // PER_ROW
    im = Image.new('RGBA', (PER_ROW * CELL, rows * CELL), BG + (255,))
    dr = ImageDraw.Draw(im)
    for i, (n, ps) in enumerate(frames):
        cx, cy = (i % PER_ROW) * CELL, (i // PER_ROW) * CELL
        if (i % PER_ROW + i // PER_ROW) % 2:
            dr.rectangle([cx, cy, cx + CELL - 1, cy + CELL - 1], fill=BG2 + (255,))
        for p, x, y, fx, fy, pn in place(ps):
            if pn != PLAYER_PALETTE:
                continue                       # tools in their own colors: left out
            px = rom.piece_pixels(p)
            for yy in range(16):
                for xx in range(16):
                    c = px[yy][xx]
                    if c:
                        X, Y = cx + x + (15 - xx if fx else xx), cy + y + (15 - yy if fy else yy)
                        if cx <= X < cx + CELL and cy <= Y < cy + CELL:
                            im.putpixel((X, Y), pal[c] + (255,))
    im.save(out)
    print(f'{len(frames)} frames, {len(player_pieces(frames))} pieces -> {out}')


def nearest(pal, c):
    return min(range(1, 16), key=lambda i: sum((pal[i][k] - c[k]) ** 2 for k in range(3)))


def cmd_pack(rom, edited, out):
    frames = player_frames(rom)
    pieces = player_pieces(frames)
    pal = rom.palette()
    im = Image.open(edited).convert('RGBA')
    orig = {p: rom.piece_pixels(p) for p in pieces}
    new = {p: [row[:] for row in orig[p]] for p in pieces}
    done = set()                          # pieces already taken from an earlier frame
    for i, (n, ps) in enumerate(frames):
        cx, cy = (i % PER_ROW) * CELL, (i // PER_ROW) * CELL
        mine = [t for t in place(ps) if t[5] == PLAYER_PALETTE]
        # the original frame: each pixel's colour and the piece on top there
        # (later pieces are drawn over earlier ones, as the game does)
        comp, owner, cover = {}, {}, {}
        for k, (p, x, y, fx, fy, pn) in enumerate(mine):
            for yy in range(16):
                for xx in range(16):
                    X, Y = x + (15 - xx if fx else xx), y + (15 - yy if fy else yy)
                    cover[(X, Y)] = (k, xx, yy)
                    c = orig[p][yy][xx]
                    if c:
                        comp[(X, Y)] = c
                        owner[(X, Y)] = (k, xx, yy)
        touched = set()
        for (X, Y), (k, xx, yy) in cover.items():
            if not (0 <= X < CELL and 0 <= Y < CELL):
                continue
            r, g, b, a = im.getpixel((cx + X, cy + Y))
            c = 0 if a < 128 or (r, g, b) in (BG, BG2) else nearest(pal, (r, g, b))
            if c == comp.get((X, Y), 0):
                continue
            k, xx, yy = owner.get((X, Y), (k, xx, yy))
            p = mine[k][0]
            if p in done:
                continue
            new[p][yy][xx] = c
            touched.add(p)
        done |= touched
    write_atlas(new, pieces, pal, out)
    print(f'{len(done)} of {len(pieces)} pieces changed -> {out}')


def write_atlas(px, pieces, pal, out):
    rows = (len(pieces) + ATLAS_ROW - 1) // ATLAS_ROW
    im = Image.new('RGBA', (ATLAS_ROW * 16, rows * 16), (0, 0, 0, 0))
    for i, p in enumerate(pieces):
        ox, oy = (i % ATLAS_ROW) * 16, (i // ATLAS_ROW) * 16
        for yy in range(16):
            for xx in range(16):
                c = px[p][yy][xx]
                if c:
                    im.putpixel((ox + xx, oy + yy), pal[c] + (255,))
    im.save(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', choices=['frames', 'pack', 'atlas'])
    ap.add_argument('--rom', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--frames', help='pack: the edited frames sheet')
    a = ap.parse_args()
    rom = Rom(a.rom)
    if a.what == 'frames':
        cmd_frames(rom, a.out)
    elif a.what == 'pack':
        if not a.frames:
            sys.exit('pack needs --frames edited.png')
        cmd_pack(rom, a.frames, a.out)
    else:
        frames = player_frames(rom)
        pieces = player_pieces(frames)
        write_atlas({p: rom.piece_pixels(p) for p in pieces}, pieces, rom.palette(), a.out)
        print(f'{len(pieces)} pieces -> {a.out}')


if __name__ == '__main__':
    main()
