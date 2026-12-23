#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# ROCKET TIGER: the boot's face (app/face.h) as a Ukrainian embroidery: an eight-pointed star (two squares, one turned an
# eighth) in the middle, a chain of rhombi round it and a border, all in cross-stitches of 6 x 6 pixels, mirrored both
# ways. The same format as the rhino-tiger's (tools/face.py): each pixel a band (high four bits: 0..13 turn through
# the app's colours, 14 white, 15 gold) and a level (low four, 0 black .. 15 the brightest).
# Usage: tools/ornament.py [preview.png]   (writes app/face.h)
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CELL, N = 6, 40                          # stitches: 40 x 40 of 6 px
TURN, WHITE, GOLD = 14, 14, 15


def stitch(U, V):
    """-> (band, on) for the stitch U, V (0..19 from the middle out, mirrored)"""
    l1, ch = U + V, max(U, V)
    big = ch <= 7 or l1 <= 10            # the star: a square and a rhombus
    inner = ch <= 5 or l1 <= 7
    if big and not inner:
        return WHITE, 1                  # its outline
    if l1 <= 1:
        return GOLD, 1                   # the heart
    if inner:                            # inside: a rhombus in gold, crosses round it
        if l1 == 3 or (l1 == 5 and U != V):
            return GOLD, 1
        return (2, 1) if (U + V) % 2 == 0 and ch >= 4 else (0, 0)
    if ch >= 18:                         # the border: a running line of triangles
        k = (U if V >= 18 else V) % 6
        depth = (V if V >= 18 else U) - 18
        return (11 + (min(U, V) // 6) % 3, 1) if depth <= 2 - abs(k - 3) + 1 and depth >= 0 else (0, 0)
    if ch == 17:
        return (0, 0)
    d = (U + V) % 6, (abs(U - V)) % 6    # the rhombus chain: two sets of diagonals
    if d[0] == 0 or d[1] == 0:
        return (3 + ch // 3) % TURN, 1
    if d[0] == 3 and d[1] == 3:          # a small star in each rhombus
        return (6 + l1 // 4) % TURN, 1
    return (0, 0)


def main():
    face = bytearray(240 * 240)
    for cy in range(N):
        for cx in range(N):
            U, V = int(abs(cx - 19.5)), int(abs(cy - 19.5))
            band, on = stitch(U, V)
            if not on:
                continue
            for py in range(CELL):
                for px in range(CELL):
                    a, b = abs(px - py), abs(px + py - (CELL - 1))
                    lv = 15 if min(a, b) == 0 else 9 if min(a, b) == 1 else 0
                    if px in (0, CELL - 1) or py in (0, CELL - 1):
                        lv = min(lv, 6)  # (a gap between stitches)
                    if lv:
                        face[(cy * CELL + py) * 240 + cx * CELL + px] = band << 4 | lv
    L = ['/* SPDX-License-Identifier: GPL-3.0-only', ' * Copyright (C) 2026 hacha; ROCKET TIGER\'s embroidery */',
         '/* The boot\'s face: a Ukrainian embroidery, 240 x 240, row by row, a byte a pixel: its band (high four bits: 0..13',
         ' * turn through the colours, 14 white, 15 gold) and its level (low four). Made by tools/ornament.py. */',
         '#define FACE_W 240', '#define FACE_H 240', '#define FACE_TURN %d' % TURN,
         'static const uint8_t FACE[FACE_W * FACE_H] = {']
    for k in range(0, len(face), 24):
        L.append('    ' + ', '.join('0x%02X' % v for v in face[k:k + 24]) + ',')
    L.append('};')
    open(os.path.join(HERE, '..', 'app', 'face.h'), 'w').write('\n'.join(L) + '\n')
    if len(sys.argv) > 1:
        from PIL import Image
        UA = [(220, 30, 40), (255, 210, 0), (40, 110, 255)]
        im = Image.new('RGB', (240, 240))
        for i, v in enumerate(face):
            b, l = v >> 4, v & 15
            c = (255, 255, 255) if b == WHITE else (255, 190, 40) if b == GOLD else UA[b % 3]
            im.putpixel((i % 240, i // 240), tuple(x * l // 15 for x in c))
        im.resize((480, 480), Image.NEAREST).save(sys.argv[1])
    print('app/face.h')


if __name__ == '__main__':
    main()
