#!/usr/bin/env python3
"""Draws the launcher's backdrop (launcher/backdrop.png) and the icons (res/) with rsvg-convert and magick.

    tools/make_art.py

All of it is original vector art made here; nothing comes from the game."""
import math, pathlib, subprocess
R = pathlib.Path(__file__).resolve().parent.parent
RED, BLACK, YELLOW, WHITE = '#d4121a', '#111111', '#ffd400', '#ffffff'

def ring(cx, cy, r0, r1, a0, a1, c):
    p = lambda r, a: f'{cx + r * math.cos(a):.2f} {cy + r * math.sin(a):.2f}'
    big = int(a1 - a0 > math.pi)
    return f'<path d="M{p(r1, a0)} A{r1} {r1} 0 {big} 1 {p(r1, a1)} L{p(r0, a1)} A{r0} {r0} 0 {big} 0 {p(r0, a0)} Z" fill="{c}"/>'

def chip(cx, cy, r, turn=0.0):
    """A casino chip with a taxi's chequers around it and a 3 in the middle."""
    disc = lambda q, c: f'<circle cx="{cx}" cy="{cy}" r="{r * q:.2f}" fill="{c}"/>'
    o = [disc(1, BLACK), disc(.965, RED)]
    for i in range(8):
        a = turn + i * math.pi / 4
        o.append(ring(cx, cy, r * .74, r * .965, a - .17, a + .17, WHITE))
    o += [disc(.745, BLACK), disc(.725, WHITE)]
    n = 32
    for row in range(2):
        for i in range(n):
            if (i + row) % 2: continue
            a = turn + i * 2 * math.pi / n
            q = .725 - row * .075
            o.append(ring(cx, cy, r * (q - .075), r * q, a, a + 2 * math.pi / n, BLACK))
    o += [disc(.578, BLACK), disc(.55, YELLOW)]
    # The digit: two bowls and a flat top, drawn with a thick line in black and a thinner one in red.
    s = r * .3
    d = f'M{cx - s * .72} {cy - s} H{cx + s * .62} L{cx - s * .05} {cy - s * .17} C{cx + s * 1.05} {cy - s * .22} {cx + s * 1.02} {cy + s} {cx - s * .02} {cy + s} C{cx - s * .42} {cy + s} {cx - s * .72} {cy + s * .82} {cx - s * .84} {cy + s * .5}'
    for w, c in ((.62, BLACK), (.36, RED)):
        o.append(f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{s * w:.2f}" stroke-linejoin="miter" stroke-linecap="square"/>')
    return ''.join(o)

W, H = 1920, 1080
o, SLANT = [f'<rect width="{W}" height="{H}" fill="#ffb400"/>'], 420
def band(x, w, c): o.append(f'<path d="M{x} {H} L{x + SLANT} 0 H{x + SLANT + w} L{x + w} {H} Z" fill="{c}"/>')
for x, w, c in ((-900, 420, '#ff7a00'), (-480, 260, '#ff8f00'), (-220, 210, '#ffa200'), (420, 330, '#ffc21a'), (750, 260, '#ffd233'), (1010, 700, '#ffc21a'), (1500, 500, '#ff9c00')): band(x, w, c)
# A chequered strip along the top, and a stake on either side of the menu.
cell = 24
for row in range(2):
    for i in range(W // cell + 1):
        o.append(f'<rect x="{i * cell}" y="{cell * row}" width="{cell}" height="{cell}" fill="{BLACK if (i + row) % 2 else WHITE}"/>')
o.append(f'<rect y="{cell * 2}" width="{W}" height="8" fill="{RED}"/>')
o += [chip(1640, 660, 310, .2), chip(250, 800, 170, .55)]

local = R / 'local'; local.mkdir(exist_ok=True)
def write(name, w, h, body):
    (local / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}">{body}</svg>')
    return local / name
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, write('backdrop.svg', W, H, ''.join(o)), '-o', R / 'launcher/backdrop.png')
icon = write('icon.svg', 512, 512, chip(256, 256, 250))
for n in (256, 512): run('rsvg-convert', '-w', n, icon, '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
