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
SLANT = 290  # how far a band leans over the picture's height
o = [f'<rect width="{W}" height="{H}" fill="#ffd400"/>']
def band(x, w, c): o.append(f'<path d="M{x} {H} L{x + SLANT} 0 H{x + SLANT + w} L{x + w} {H} Z" fill="{c}"/>')
for x, w, c in ((-900, 650, '#ffb900'), (-250, 330, '#ffc400'), (80, 260, '#ffcc00'), (340, 420, '#ffd400'), (760, 300, '#ffda20'), (1060, 300, '#ffdf3a'), (1660, 700, '#ffc400')): band(x, w, c)
# A cab's chequered stripe down the right, leaning with the bands.
STRIPE, cell = 1374, 72
band(STRIPE - 32, 20, RED)
band(STRIPE, 270, BLACK)
band(STRIPE + 282, 20, RED)
rows = H // cell
at = lambda x, y: f'{x + SLANT * (H - y) / H:.2f} {y}'
for row in range(rows):
    y = row * cell
    for i in range(3):
        if (i + row) % 2:
            x = STRIPE + 27 + i * cell
            o.append(f'<path d="M{at(x, y)} L{at(x + cell, y)} L{at(x + cell, y + cell)} L{at(x, y + cell)} Z" fill="{WHITE}"/>')
# High Roller: a casino chip rolling in from the left.
o.append(chip(60, 560, 250, .3))

local = R / 'local'; local.mkdir(exist_ok=True)
def write(name, w, h, body):
    (local / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}">{body}</svg>')
    return local / name
run = lambda *a: subprocess.run([str(x) for x in a], check=True)
run('rsvg-convert', '-w', W, write('backdrop.svg', W, H, ''.join(o)), '-o', R / 'launcher/backdrop.png')
icon = write('icon.svg', 512, 512, chip(256, 256, 250))
for n in (256, 512): run('rsvg-convert', '-w', n, icon, '-o', R / f'res/icon_{n}.png')
run('magick', R / 'res/icon_512.png', '-define', 'icon:auto-resize=256,64,48,32,16', R / 'res/icon.ico')
