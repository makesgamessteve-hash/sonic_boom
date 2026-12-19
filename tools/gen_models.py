#!/usr/bin/env python3
"""Writes the voxel models in data/assets/models/ (CC BY 4.0, Sonic Boom contributors).
The output is plain, hand-editable Lua: tweak the files directly or change the shapes here and
re-run. Usage: python3 tools/gen_models.py"""
import math, os

OUT = os.path.join(os.path.dirname(__file__), "..", "data", "assets", "models")
NAMES = {"metal": "m", "wood": "w", "brass": "b", "white": "s", "crystal": "c", "glow": "g", "dark": "d", "stone": "o"}


def write(name, about, size, n, h, cell):
    legend = {}
    layers = []
    for y in range(h):
        rows = []
        for z in range(n):
            row = ""
            for x in range(n):
                mat = cell(x, y, z)
                ch = NAMES[mat] if mat else "."
                if mat:
                    legend[ch] = mat
                row += ch
            rows.append('"%s"' % row)
        layers.append("    { " + ",\n      ".join(rows) + " },")
    lines = ["-- %s CC BY 4.0, Sonic Boom contributors (made with tools/gen_models.py)." % about,
             "-- Layers go from the bottom up; each row runs along x, rows go along z; '.' is empty.",
             "return {",
             "  size = %s, -- metres per voxel" % size,
             "  legend = { %s }," % ", ".join('%s = "%s"' % (k, legend[k]) for k in sorted(legend)),
             "  layers = {"] + layers + ["  },", "}", ""]
    with open(os.path.join(OUT, name + ".lua"), "w") as f:
        f.write("\n".join(lines))


def drum(x, y, z):  # a wooden tom with brass hoops and a white skin
    r = math.hypot(x - 5.5, z - 5.5)
    if r > 5.6:
        return None
    if y == 9:
        return "white" if r < 4.8 else "brass"
    if y in (0, 8):
        return "brass" if r > 4.2 else ("dark" if y == 0 else None)
    if r > 4.6:
        return "metal" if (x + z + y) % 7 == 0 else "wood"
    return None


def gong_frame(x, y, z):  # two posts and a crossbeam, in the plane z = 8
    if z != 8:
        return None
    if x in (0, 15) and y < 20:
        return "wood"
    if y >= 18 and y < 20:
        return "wood"
    if y == 0 and x in (1, 14):
        return "stone"
    return None


def gong_disc(x, y, z):  # a hanging brass disc with a dark boss
    r = math.hypot(x - 6, y - 6)
    if z != 6 or r > 6.2:
        return None
    return "dark" if r < 1.6 else "brass"


def lantern(x, y, z):  # a post with a glass lantern on top
    c = abs(x - 3) <= 0 and abs(z - 3) <= 0
    if y < 10:
        return "wood" if c else ("stone" if y == 0 and abs(x - 3) <= 1 and abs(z - 3) <= 1 else None)
    if y in (10, 16):
        return "metal" if abs(x - 3) <= 3 and abs(z - 3) <= 3 else None
    if y == 17:
        return "metal" if abs(x - 3) <= 1 and abs(z - 3) <= 1 else None
    if y < 16:
        edge = abs(x - 3) == 3 or abs(z - 3) == 3
        corner = abs(x - 3) == 3 and abs(z - 3) == 3
        if corner:
            return "metal"
        if edge:
            return "crystal"
        if 12 <= y <= 14 and abs(x - 3) <= 1 and abs(z - 3) <= 1:
            return "glow"
    return None


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    write("drum", "Tom drum.", 0.14, 12, 10, drum)
    write("gong_frame", "Gong stand.", 0.16, 16, 20, gong_frame)
    write("gong_disc", "Gong disc.", 0.16, 13, 13, gong_disc)
    write("lantern", "Glass lantern on a post.", 0.14, 7, 18, lantern)
