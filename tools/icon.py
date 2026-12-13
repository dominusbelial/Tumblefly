#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Draw the Tumblefly launcher icon (app/icon.png, 300x300 RGBA) from scratch.

A Lorenz butterfly trail inside a spinning heptagon with two balls, in the app's colours.
Run from the project root: python3 tools/icon.py
"""
import math
from PIL import Image, ImageDraw

S = 4                      # supersampling factor
W = 300 * S
BG = (17, 24, 39)          # app background
PANEL = (27, 38, 59)
MINT = (94, 234, 190)
BLUE = (110, 150, 220)
ORANGE = (240, 140, 70)
GOLD = (250, 200, 90)

img = Image.new("RGBA", (W, W), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

# Rounded square like the stock launcher icons (margin, soft corners).
m, r = 34 * S, 54 * S
d.rounded_rectangle((m, m, W - m, W - m), r, fill=BG, outline=PANEL, width=6 * S)
cx = cy = W / 2

# Heptagon (Tumbler), slightly rotated.
R = 80 * S
rot = math.radians(-8)
pts = [(cx + R * math.sin(rot + 2 * math.pi * k / 7), cy - R * math.cos(rot + 2 * math.pi * k / 7))
       for k in range(7)]
d.line(pts + [pts[0]], fill=BLUE, width=5 * S, joint="curve")
# Highlight the bottom walls that the balls are hitting.
low = sorted(range(7), key=lambda k: -pts[k][1])[:3]
low.sort()
for a, b in ((low[0], low[1]), (low[1], low[2])):
    if abs(a - b) == 1 or {a, b} == {0, 6}:
        d.line((pts[a], pts[b]), fill=GOLD, width=7 * S)

# Lorenz attractor (Butterfly), RK4, sigma 10, beta 8/3, rho 28, projected on x/z.
def f(x, y, z):
    return 10 * (y - x), x * (28 - z) - y, x * y - 8 / 3 * z

x, y, z, h = 0.1, 0.0, 0.0, 0.006
trail = []
for i in range(9000):
    k1 = f(x, y, z)
    k2 = f(x + h / 2 * k1[0], y + h / 2 * k1[1], z + h / 2 * k1[2])
    k3 = f(x + h / 2 * k2[0], y + h / 2 * k2[1], z + h / 2 * k2[2])
    k4 = f(x + h * k3[0], y + h * k3[1], z + h * k3[2])
    x += h / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0])
    y += h / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])
    z += h / 6 * (k1[2] + 2 * k2[2] + 2 * k3[2] + k4[2])
    if i > 500:
        trail.append((cx + x * 2.25 * S, cy + 4 * S - (z - 25) * 2.15 * S))
n = len(trail)
for i in range(1, n):
    t = i / n
    col = tuple(int(ORANGE[c] * (0.35 + 0.65 * t) + BG[c] * (0.65 - 0.65 * t)) for c in range(3))
    d.line((trail[i - 1], trail[i]), fill=col, width=int(2.2 * S))

# Two balls resting near the lowest corner.
for bx, by, col in ((cx - 13 * S, cy + 58 * S, MINT), (cx + 11 * S, cy + 63 * S, BLUE)):
    rr = 10 * S
    d.ellipse((bx - rr, by - rr, bx + rr, by + rr), fill=col, outline=BG, width=2 * S)

img.resize((300, 300), Image.LANCZOS).save("app/icon.png", optimize=True)
print("wrote app/icon.png")
