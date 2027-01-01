"""Write 3ds_port/include/3ds_shiny_icon_map.h: which colour of a species' battle picture each colour of its menu icon stands for.

HeartGold's menu icons share a few palettes and have no shiny one; its battle pictures have both. For every icon this pairs its
colours with the picture's by moving the icon's pixel shares onto the picture's at the least colour difference (a colour of the picture
takes at most a little more than its own share), so a body goes to the body and an outline to the outline. The port then gives a shiny
one's icon the picture's shiny colours (CtrGen4_IconShiny). Only the pairs are written, 0 where nothing changes: no colour, no picture.

usage: python3 tools/make_shiny_icon_map.py CACHE_DIR      (the Builder's download cache of the pinned HeartGold commit)
"""
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'builder'))
from firered3ds_builder import gen4_sprites, gen4_sources  # noqa: E402

OUT = ROOT / '3ds_port/include/3ds_shiny_icon_map.h'
KEYS = 414
SHARE, SLACK = 1.15, 0.005      # how much more than its share a picture's colour may take
SAME = 20                       # a colour the shiny palette moves less than this stays


def luma(c):
    y = (2 * c[0] + 5 * c[1] + c[2]) / 8
    return y, c[0] - y, c[1] - y, c[2] - y


def cost(a, b):
    a, b = luma(a), luma(b)
    return .5 * (a[0] - b[0]) ** 2 + sum((a[j] - b[j]) ** 2 for j in (1, 2, 3))


def transport(supply, capacity, costs):
    """The least-cost flow of `supply` into `capacity` (successive shortest paths): flow[i][k]."""
    n, m = len(supply), len(capacity)
    flow, left, room = [[0] * m for _ in supply], list(supply), list(capacity)
    while any(left):
        dist = [0.0 if left[i] else float('inf') for i in range(n)] + [float('inf')] * m
        back = [None] * (n + m)
        changed = True
        while changed:
            changed = False
            for i in range(n):
                for k in range(m):
                    if dist[i] + costs[i][k] < dist[n + k] - 1e-7:
                        dist[n + k], back[n + k], changed = dist[i] + costs[i][k], i, True
                    if flow[i][k] and dist[n + k] - costs[i][k] < dist[i] - 1e-7:
                        dist[i], back[i], changed = dist[n + k] - costs[i][k], n + k, True
        end = min((k for k in range(m) if room[k]), key=lambda k: dist[n + k])
        path, at = [], n + end
        while back[at] is not None:
            path.append((back[at], at))
            at = back[at]
        amount = min([left[at], room[end]] + [flow[b][a - n] for a, b in path if a >= n])
        for a, b in path:
            if a < n:
                flow[a][b - n] += amount
            else:
                flow[b][a - n] -= amount
        left[at] -= amount
        room[end] -= amount
    return flow


def pairs(icon, front, back):
    _, _, colours, rows = gen4_sprites.read_png(icon)
    _, _, normal, picture = gen4_sprites.read_png(front)
    shiny = gen4_sprites.read_png(back)[2]
    used = Counter(v for row in rows for v in row if v)
    shown = Counter(v for row in picture for v in row[:80] if v)
    mine, theirs, total = sorted(used), sorted(shown), sum(used.values())
    capacity = [int((SHARE * shown[k] / sum(shown.values()) + SLACK) * total) + 1 for k in theirs]
    flow = transport([used[i] for i in mine], capacity, [[cost(colours[i], normal[k]) for k in theirs] for i in mine])
    out = [0] * 16
    for i, row in zip(mine, flow):
        k = theirs[row.index(max(row))]
        if max(abs(a - b) for a, b in zip(normal[k][:3], shiny[k][:3])) >= SAME:
            out[i] = k
    return out


def main():
    cache = Path(sys.argv[1])
    number = {row[0]: row[2] for row in gen4_sources.FILES if row[1] == 'icon'}
    lines = []
    for key in range(KEYS):
        row = [0] * 16
        if key:
            if key > 386:
                name = 'unown_%02d' % (key - 386)
            elif key == 386:
                name = 'deoxys_01'
            else:
                name = '%03d_male' % key
                if not (cache / (name + '_front.png')).exists():
                    name = '%03d_female' % key
            row = pairs(*((cache / part).read_bytes() for part in ('icon_%08d.png' % number[key], name + '_front.png', name + '_back.png')))
        lines.append('    {%s},' % ', '.join('0x%02x' % (row[i] | row[i + 1] << 4) for i in range(0, 16, 2)))
    OUT.write_text('''/* Written by tools/make_shiny_icon_map.py: do not edit. For each menu icon (the keys of CtrGen4_IconTiles) and each of its 16 colours, a
 * nibble each: the colour of the species' battle picture it stands for, 0 where a shiny one keeps it. */
static const uint8_t kShinyIconMap[%d][8] = {
%s
};
''' % (KEYS, '\n'.join(lines)), encoding='utf-8')


if __name__ == '__main__':
    main()
