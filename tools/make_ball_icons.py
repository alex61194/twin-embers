#!/usr/bin/env python3
"""Builds the Poke Ball lower screen's icons: 3ds_port/include/ball_icons.h.

HOME's six keys (POKeDEX, POKeMON, BAG, the Trainer Card, SAVE and OPTIONS), the running shoe (for HOME's switch and for
RUN in battle) and the Poke Ball of the battle menu. They are drawn here (no game pixels) as shapes at sixteen times their
size and reduced, so each one has smooth edges: RGB565 colours with a coverage of 0 to 15 beside them.

Needs Pillow; it is a development tool and its output is committed. Run it again after changing the art.
    make_ball_icons.py [--sheet preview.png]
"""
import math
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / '3ds_port/include/ball_icons.h'
S = 16                                                  # drawn this many times larger
INK = (44, 20, 32)
WHITE = (255, 255, 255)
RED, RED_SH, RED_HI = (236, 64, 48), (188, 32, 40), (255, 132, 104)
STEEL, STEEL_SH, STEEL_HI = (214, 220, 232), (152, 162, 188), (250, 252, 255)


class Art:
    """A picture in units of its final pixels; every part is a flat shape, later ones over earlier ones."""
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.img = Image.new('RGBA', (w * S, h * S), (0, 0, 0, 0))

    def mask(self, draw):
        m = Image.new('L', self.img.size, 0)
        draw(ImageDraw.Draw(m))
        return m

    def put(self, colour, mask, inside=None):
        if inside is not None:
            mask = ImageChops.multiply(mask, inside)
        self.img.paste(colour + (255,), (0, 0), mask)
        return mask

    def rect(self, x0, y0, x1, y1, r=0.0):
        return self.mask(lambda d: d.rounded_rectangle([x0 * S, y0 * S, x1 * S - 1, y1 * S - 1], r * S, fill=255))

    def disc(self, cx, cy, r, ry=None):
        ry = r if ry is None else ry
        return self.mask(lambda d: d.ellipse([(cx - r) * S, (cy - ry) * S, (cx + r) * S - 1, (cy + ry) * S - 1], fill=255))

    def poly(self, *points):
        return self.mask(lambda d: d.polygon([(x * S, y * S) for x, y in points], fill=255))

    def curve(self, *points):
        """A closed smooth curve through `points` (Catmull-Rom)."""
        out, n = [], len(points)
        for i in range(n):
            a, b, c, e = (points[(i + k - 1) % n] for k in range(4))
            for k in range(16):
                t = k / 16
                out.append(tuple(0.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - e[j]) * t * t
                                        + (3 * b[j] - a[j] - 3 * c[j] + e[j]) * t ** 3) for j in (0, 1)))
        return self.poly(*out)

    def shaded(self, mask, base, shadow, light=None, by=1.6):
        """`mask` in `base`, its lower right edge in `shadow`, its upper left edge in `light`."""
        d = round(by * S)
        self.put(base, mask)
        self.put(shadow, ImageChops.subtract(mask, ImageChops.offset(mask, -d, -d)))
        if light:
            d = round(by * S * 0.6)
            self.put(light, ImageChops.subtract(mask, ImageChops.offset(mask, d, d)))

    def done(self, line=1.0):
        """The dark outline around the whole, then down to its real size."""
        a = self.img.getchannel('A')
        r = round(line * S)
        fat = a.filter(ImageFilter.GaussianBlur(r * 0.55)).point(lambda v: 255 if v > 9 else 0)
        whole = Image.new('RGBA', self.img.size, INK + (0,))
        whole.paste(INK + (255,), (0, 0), fat)
        whole.alpha_composite(self.img)
        return whole.resize((self.w, self.h), Image.BOX)


def ball(size):
    a = Art(size, size)
    c, r = size / 2, size / 2 - 1.2
    k = size / 24
    body = a.disc(c, c, r)
    a.put((244, 244, 250), body)
    a.put((188, 194, 214), ImageChops.subtract(body, a.disc(c - 1.6 * k, c - 2.2 * k, r)))
    top = ImageChops.multiply(body, a.rect(0, 0, size, c))
    a.put(RED, top)
    a.put(RED_SH, ImageChops.multiply(top, ImageChops.subtract(body, a.disc(c - 2.2 * k, c - 0.4 * k, r))))
    a.put(RED_HI, a.disc(c - 4.6 * k, c - 5.6 * k, 2.6 * k, 1.7 * k))
    a.put(WHITE, a.disc(c - 5.0 * k, c - 6.0 * k, 1.1 * k, 0.8 * k))
    a.put(INK, ImageChops.multiply(body, a.rect(0, c - 1.15 * k, size, c + 1.15 * k)))
    a.put(INK, a.disc(c, c, 4.3 * k))
    a.put(WHITE, a.disc(c, c, 3.0 * k))
    a.put((206, 210, 226), ImageChops.subtract(a.disc(c, c, 3.0 * k), a.disc(c - 0.7 * k, c - 0.7 * k, 2.7 * k)))
    return a.done(1.1 * k)


def pokedex():
    a = Art(24, 24)
    a.shaded(a.rect(3.2, 1.6, 20.8, 22.4, 2.6), (250, 88, 68), (200, 40, 44), (255, 164, 136), 1.3)
    a.put(INK, a.rect(3.2, 8.5, 20.8, 9.5))
    a.put(INK, a.disc(7.6, 5.1, 3.1))                   # the lens and its three lights
    a.put(WHITE, a.disc(7.6, 5.1, 2.6))
    a.put((64, 168, 240), a.disc(7.6, 5.1, 1.95))
    a.put((190, 232, 255), a.disc(7.0, 4.5, 0.75))
    for x, c in ((12.5, (255, 96, 88)), (15.3, (255, 212, 72)), (18.1, (104, 216, 112))):
        a.put(INK, a.disc(x, 4.1, 1.25))
        a.put(c, a.disc(x, 4.1, 0.9))
    a.put(INK, a.rect(5.6, 11.0, 18.4, 18.2, 1.4))      # the screen
    a.put((240, 244, 248), a.rect(6.1, 11.5, 17.9, 17.7, 1.1))
    a.put((96, 200, 160), a.rect(7.3, 12.5, 16.7, 16.7, 0.5))
    a.put((168, 236, 204), a.poly((7.3, 12.5), (12.4, 12.5), (8.6, 16.7), (7.3, 16.7)))
    a.put(INK, a.disc(7.5, 20.1, 1.05))
    a.put(STEEL_HI, a.rect(10.4, 19.5, 13.4, 20.6, 0.5))
    a.put((255, 212, 72), a.rect(14.6, 19.5, 17.6, 20.6, 0.5))
    return a.done()


def bag():
    a = Art(24, 24)
    Y, Y_SH, Y_HI, D = (250, 200, 72), (214, 148, 40), (255, 232, 148), (156, 92, 32)
    hoop = ImageChops.subtract(a.rect(8.2, 1.4, 15.8, 8, 3.2), a.rect(10.0, 3.2, 14.0, 9, 1.8))
    a.put((112, 120, 152), hoop)
    for x0, x1 in ((2.2, 6.4), (17.6, 21.8)):           # side pockets
        a.shaded(a.rect(x0, 12.0, x1, 20.4, 1.8), (238, 168, 56), (190, 120, 32), None, 1.0)
    body = a.rect(4.2, 4.6, 19.8, 22.4, 4.6)
    a.shaded(body, Y, Y_SH, Y_HI, 1.5)
    flap = a.curve((4.4, 8.0), (7.4, 4.9), (16.6, 4.9), (19.6, 8.0), (19.4, 11.4), (12, 13.6), (4.6, 11.4))
    flap = ImageChops.multiply(flap, body)
    a.put(D, ImageChops.multiply(ImageChops.offset(flap, 0, round(0.9 * S)), body))
    a.shaded(flap, (255, 214, 96), (232, 172, 56), (255, 240, 176), 1.1)
    a.put(D, a.rect(6.6, 14.9, 17.4, 21.2, 1.9))        # the front pocket
    a.shaded(a.rect(7.3, 15.6, 16.7, 20.5, 1.4), (255, 220, 112), (226, 164, 56), None, 1.0)
    a.put(INK, a.rect(10.1, 11.2, 13.9, 15.4, 1.0))     # the clasp
    a.shaded(a.rect(10.7, 11.8, 13.3, 14.8, 0.6), STEEL_HI, STEEL_SH, None, 0.8)
    return a.done()


def card():
    a = Art(24, 24)
    a.shaded(a.rect(1.6, 4.2, 22.4, 19.8, 2.2), (248, 250, 255), (184, 196, 220), None, 1.2)
    a.put((56, 132, 224), ImageChops.multiply(a.rect(1.6, 4.2, 22.4, 19.8, 2.2), a.rect(0, 0, 24, 7.9)))
    a.put((132, 192, 248), ImageChops.multiply(a.rect(1.6, 4.2, 22.4, 19.8, 2.2), a.rect(0, 0, 24, 5.2)))
    a.put((40, 92, 168), a.rect(1.6, 7.9, 22.4, 8.6))
    frame = a.rect(3.6, 10.0, 10.6, 18.0, 0.8)
    a.put((168, 216, 248), frame)                       # the trainer: cap, face, jacket
    a.put((204, 52, 48), ImageChops.multiply(a.disc(7.1, 18.6, 3.3, 2.8), frame))
    a.put((252, 212, 176), a.disc(7.1, 13.9, 1.95))
    a.put((92, 56, 40), ImageChops.subtract(a.disc(7.1, 13.7, 2.15), a.rect(0, 13.9, 24, 24)))
    a.put(RED, ImageChops.subtract(a.disc(7.1, 13.3, 2.45), a.rect(0, 13.2, 24, 24)))
    a.put(RED_SH, a.rect(7.0, 12.7, 10.0, 13.4, 0.3))
    for y, w, c in ((10.6, 9.0, (88, 104, 144)), (13.2, 6.6, (160, 172, 200))):
        a.put(c, a.rect(12.2, y, 12.2 + w, y + 1.3, 0.6))
    for x, c in ((13.1, (255, 196, 56)), (16.3, (96, 200, 120)), (19.5, (232, 104, 168))):
        a.put(c, a.disc(x, 17.0, 1.15))
    return a.done()


def save():
    a = Art(24, 24)
    B, B_SH, B_HI = (64, 128, 232), (40, 84, 176), (136, 184, 255)
    a.shaded(a.poly((3.4, 2.2), (17.8, 2.2), (21.8, 6.2), (21.8, 20.6), (20.6, 21.8), (3.4, 21.8), (2.2, 20.6), (2.2, 3.4)), B, B_SH, B_HI, 1.2)
    a.put((36, 60, 120), a.rect(6.2, 2.2, 16.6, 9.0, 0.6))
    a.shaded(a.rect(7.0, 2.2, 16.0, 8.4, 0.4), STEEL, STEEL_SH, STEEL_HI, 0.8)
    a.put((56, 72, 120), a.rect(12.4, 3.4, 14.5, 7.2, 0.3))
    a.put((36, 60, 120), a.rect(5.0, 11.6, 19.0, 21.8, 0.8))
    a.put((252, 252, 255), a.rect(5.7, 12.3, 18.3, 21.8, 0.5))
    a.put(RED, a.rect(5.7, 12.3, 18.3, 14.1))
    for y in (16.0, 18.5):
        a.put((168, 180, 208), a.rect(7.4, y, 16.6, y + 1.1, 0.5))
    return a.done()


def options():
    a = Art(24, 24)
    c, teeth = 12.0, 8
    wheel = a.disc(c, c, 7.9)
    for i in range(teeth):
        t = 2 * math.pi * i / teeth
        ux, uy, vx, vy = math.cos(t), math.sin(t), -math.sin(t), math.cos(t)
        at = lambda r, s: (c + ux * r + vx * s, c + uy * r + vy * s)
        wheel = ImageChops.lighter(wheel, a.poly(at(6, -2.7), at(10.7, -1.75), at(10.7, 1.75), at(6, 2.7)))
    a.shaded(wheel, STEEL, STEEL_SH, STEEL_HI, 1.2)
    a.put(STEEL_SH, a.disc(c, c, 5.9))
    a.put((232, 236, 246), a.disc(c + 0.35, c + 0.35, 5.35))
    hole = a.disc(c, c, 3.1)
    a.put(INK, a.disc(c, c, 4.1))
    a.img.paste((0, 0, 0, 0), (0, 0), hole)
    out = a.done()
    return out


def shoe(w, h, body=(RED, RED_SH, RED_HI), panel=((176, 28, 44), (136, 16, 36)), stripe=WHITE, tilt=14, room=(0, 0, 0, 0), dust=(), small=False):
    """A running shoe, its toe to the right and `tilt` degrees down, in what `room` (left, top, right, bottom) leaves of w by h;
    `small` leaves out what would not be read at that size."""
    a = Art(w, h)
    t = math.radians(tilt)
    turn = lambda x, y: (x * math.cos(t) - y * math.sin(t), x * math.sin(t) + y * math.cos(t))
    corner = [turn(x, y) for x, y in ((4, 36), (13, 8), (46, 6), (96, 50), (95, 62), (80, 70), (10, 70))]
    x0, x1 = min(p[0] for p in corner), max(p[0] for p in corner)
    y0, y1 = min(p[1] for p in corner), max(p[1] for p in corner)
    left, top, right, bottom = (r + 1.1 for r in room)
    k = min((w - left - right) / (x1 - x0), (h - top - bottom) / (y1 - y0))
    ox = left + ((w - left - right) - k * (x1 - x0)) / 2 - k * x0
    oy = top + ((h - top - bottom) - k * (y1 - y0)) / 2 - k * y0
    P = lambda *p: [(ox + k * turn(*q)[0], oy + k * turn(*q)[1]) for q in p]
    for x, y, r in dust:                                # the cloud it leaves behind, in final pixels
        a.put((190, 200, 226), a.disc(x, y, r))
    for x, y, r in dust:
        a.put(WHITE, a.disc(x - r * 0.1, y - r * 0.2, r * 0.82))
    tongue = a.curve(*P((33, 24), (39, 12), (44, 9), (50, 11), (55, 24), (44, 34)))
    a.shaded(tongue, stripe, (196, 200, 220), None, 2.2 * k)
    upper = a.curve(*P((9, 54), (8, 42), (9, 28), (10, 16), (14, 11), (19, 12), (24, 16), (32, 19), (40, 18), (47, 17), (53, 22), (62, 33), (76, 40), (88, 45), (94, 53), (90, 60), (50, 60), (14, 60)))
    a.shaded(upper, *body, 3.2 * k)
    a.put(panel[0], ImageChops.multiply(upper, a.curve(*P((2, 60), (2, 26), (8, 24), (17, 30), (25, 44), (30, 62)))))      # the heel's panel
    a.put(panel[1], ImageChops.multiply(upper, a.curve(*P((2, 64), (2, 48), (14, 50), (26, 53), (32, 64)))))
    a.put(stripe, ImageChops.multiply(upper, a.poly(*P((9, 13), (15, 9), (19, 12), (16, 21), (8, 21)))))                     # the pull tab
    a.put(panel[0], ImageChops.multiply(upper, a.curve(*P((70, 62), (72, 52), (80, 46), (90, 44), (100, 54), (96, 64)))))    # the toe cap
    a.put(body[2], ImageChops.multiply(upper, a.curve(*P((80, 47.5), (86, 46.5), (91, 50), (86, 50.5)))))
    for x in (38,) if small else (34, 45):                                  # two slanted bands on the side
        a.put(stripe, ImageChops.multiply(upper, a.poly(*P((x + 7, 32), (x + 13.5, 34.5), (x + 4, 60), (x - 4, 60)))))
    a.put(panel[1], ImageChops.multiply(upper, a.curve(*P((14, 14), (20, 12), (26, 16.5), (33, 19), (41, 17.5), (39, 23.5), (30, 25), (20, 22)))))  # the collar
    for x, y in ((49, 20), (58.5, 29), (68, 36)) if small else ((46.5, 17.5), (53, 24), (60, 30.5), (67.5, 35.5)):                                                                 # the laces
        a.put(panel[1], a.poly(*P((x - 1.5, y - 1.5), (x + 4.2, y + 0.5), (x - 1.0, y + 12), (x - 7.2, y + 9.8))))
        a.put(stripe, a.curve(*P((x, y - 3.2), (x + 3.6, y - 1), (x - 1.4, y + 9.4), (x - 5.4, y + 8))))
    sole = a.curve(*P((5, 51), (14, 54), (30, 55.5), (46, 53.5), (60, 54.5), (76, 57), (88, 55.5), (95, 51.5), (97, 57), (92, 64), (80, 67.5), (62, 66.5), (48, 64.5), (34, 67.5), (12, 68), (5, 63), (3, 56)))
    a.shaded(sole, (252, 252, 255), (182, 192, 216), None, 3.0 * k)
    a.put(panel[0], ImageChops.multiply(sole, a.curve(*P((2, 63.5), (12, 65), (34, 64.5), (48, 61.5), (62, 63.5), (80, 64.5), (98, 57), (98, 72), (2, 74)))))
    return a.done(1.0)


SET = [('Dex', pokedex()), ('Party', ball(24)), ('Bag', bag()), ('Card', card()), ('Save', save()), ('Options', options()),
       ('Shoe', shoe(34, 29, tilt=10, small=True)),
       ('RunShoe', shoe(48, 40, tilt=10, room=(8, 0, 0, 2), dust=((7.5, 31, 5.2), (14.5, 34.5, 4.0), (4.6, 23.6, 2.9), (21, 36, 2.6)))), ('BattleBall', ball(36))]


def rgb565(c):
    return (c[0] * 31 + 127) // 255 << 11 | (c[1] * 63 + 127) // 255 << 5 | (c[2] * 31 + 127) // 255


def table(name, im):
    # Straight colour: the average of the covered part alone, so that the edge does not darken twice.
    px = list(im.convert('RGBA').getdata())
    col = [rgb565(p) if p[3] else 0 for p in px]
    cov = [(p[3] * 15 + 127) // 255 for p in px]
    lines = ['static const uint16_t kBall%sPx[%d] = {' % (name, len(px))]
    lines += ['    ' + ' '.join('0x%04x,' % v for v in col[i:i + 16]) for i in range(0, len(col), 16)] + ['};']
    lines += ['static const uint8_t kBall%sA[%d] = {' % (name, len(px))]
    lines += ['    ' + ' '.join('%d,' % v for v in cov[i:i + 32]) for i in range(0, len(cov), 32)] + ['};']
    return lines


def main():
    if '--sheet' in sys.argv:
        z, x = 8, 8
        sheet = Image.new('RGB', (sum(im.width * z + 8 for _, im in SET) + 8, 40 * z), (178, 30, 32))
        for _, im in SET:
            big = im.resize((im.width * z, im.height * z), Image.NEAREST)
            sheet.paste(big, (x, 8), big)
            x += big.width + 8
        sheet.save(sys.argv[sys.argv.index('--sheet') + 1])
        return
    out = ['/* Generated by tools/make_ball_icons.py (port-authored art, no game pixels). Do not edit: change the script and run it again. */',
           '#ifndef BALL_ICONS_H', '#define BALL_ICONS_H', '', '#include <stdint.h>', '',
           '/* RGB565 and, beside it, how much of the pixel it covers (0 to 15). */',
           'typedef struct { uint8_t w, h; const uint16_t *px; const uint8_t *a; } BallIconArt;', '']
    for name, im in SET:
        out += table(name, im)
    out += ['', '/* HOME\'s keys in the order of PT_POKEDEX .. PT_OPTIONS, then the shoe of the running switch, RUN\'s and the battle menu\'s ball. */',
            'enum { BALL_ICON_SHOE = 6, BALL_ICON_RUN, BALL_ICON_BALL, BALL_ICON_COUNT };',
            'static const BallIconArt kBallIcon[BALL_ICON_COUNT] = {']
    out += ['    {%d, %d, kBall%sPx, kBall%sA},' % (im.width, im.height, name, name) for name, im in SET]
    out += ['};', '', '#endif', '']
    OUT.write_text('\n'.join(out), encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
