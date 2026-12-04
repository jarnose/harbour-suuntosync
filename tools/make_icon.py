#!/usr/bin/env python3
"""Draws the launcher icon in the Sailfish OS app-icon style.

The shape language was measured from the stock launcher icons on a device
(/usr/share/themes/sailfish-default/silica/z1.5/icons/icon-launcher-*.png):
the icon fills the whole canvas, no padding, and every corner is either a
full quarter circle (radius = half the icon) or perfectly square. Most of
the stock icons are a circle with one or two corners squared off. The fill
is a vivid diagonal gradient, the glyph is cream and light with a soft drop
shadow, and there is one accent colour.

Run:  python3 tools/make_icon.py        (needs only Pillow)
It writes icons/<size>x<size>/harbour-suuntosync.png for the four sizes the
Harbour rules ask for, from one 2048 px master drawn once.
"""
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

M = 2048                      # master canvas
U = M / 1024.0                # 1024-unit drawing grid -> master pixels
SIZES = (86, 108, 128, 172)

# Which corners are square. Sailfish icons mix these freely; one square
# corner (top right) is the same family as To-do and File manager.
SQUARE = {"tl": False, "tr": True, "bl": False, "br": False}


def u(v):
    return int(round(v * U))


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(len(a)))


def hexc(h, a=255):
    h = h.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


def shape_mask():
    """Circle with the chosen corners squared off, full bleed."""
    m = Image.new("L", (M, M), 0)
    d = ImageDraw.Draw(m)
    # The stock circles sit about half a pixel in from the canvas edge at
    # 128 px (quarter coverage 0.77, where a circle flush to the edge gives
    # 0.79); the squared corners run right to it.
    inset = 10
    d.ellipse((inset, inset, M - 1 - inset, M - 1 - inset), fill=255)
    h = M // 2
    cells = {"tl": (0, 0, h, h), "tr": (h, 0, M, h),
             "bl": (0, h, h, M), "br": (h, h, M, M)}
    for k, sq in SQUARE.items():
        if sq:
            d.rectangle(cells[k], fill=255)
    return m


def diagonal(c1, c2, mid=None):
    """Top-left to bottom-right gradient, no numpy."""
    g = Image.linear_gradient("L").resize((M, M))
    gx = g.rotate(90).transpose(Image.FLIP_LEFT_RIGHT)
    t = ImageChops.add(gx, g, scale=2)
    a = Image.new("RGBA", (M, M), c1)
    b = Image.new("RGBA", (M, M), c2)
    out = Image.composite(b, a, t)
    if mid is not None:
        # a gentle highlight band through the middle, as the stock icons have
        hi = Image.new("RGBA", (M, M), mid)
        band = t.point(lambda v: max(0, 255 - abs(v - 110) * 3))
        band = band.point(lambda v: v // 5)
        out = Image.composite(hi, out, band)
    return out


def vertical(c1, c2, box):
    x0, y0, x1, y1 = box
    w, h = x1 - x0, y1 - y0
    g = Image.linear_gradient("L").resize((w, h))
    return Image.composite(Image.new("RGBA", (w, h), c2),
                           Image.new("RGBA", (w, h), c1), g)


def shadow(layer_mask, dy=14, blur=22, alpha=70):
    s = layer_mask.filter(ImageFilter.GaussianBlur(blur * U / 2))
    s = ImageChops.offset(s, 0, u(dy))
    return s.point(lambda v: v * alpha // 255)


def put(canvas, fill_rgba, mask, sh=True, **kw):
    """Paste a coloured shape, with a soft shadow under it."""
    if sh:
        canvas.alpha_composite(
            Image.composite(Image.new("RGBA", (M, M), (0, 20, 60, 255)),
                            Image.new("RGBA", (M, M), (0, 0, 0, 0)),
                            shadow(mask, **kw)))
    if isinstance(fill_rgba, Image.Image):
        layer = Image.new("RGBA", (M, M), (0, 0, 0, 0))
        layer.paste(fill_rgba, (0, 0))
    else:
        layer = Image.new("RGBA", (M, M), fill_rgba)
    layer.putalpha(ImageChops.multiply(layer.split()[3], mask))
    canvas.alpha_composite(layer)


def rrect(box, r):
    m = Image.new("L", (M, M), 0)
    ImageDraw.Draw(m).rounded_rectangle(
        [u(v) for v in box], radius=u(r), fill=255)
    return m


def disc(cx, cy, r):
    m = Image.new("L", (M, M), 0)
    ImageDraw.Draw(m).ellipse(
        (u(cx - r), u(cy - r), u(cx + r), u(cy + r)), fill=255)
    return m


def vgrad_full(c1, c2, y0, y1):
    g = Image.new("L", (M, M), 0)
    gd = ImageDraw.Draw(g)
    for y in range(u(y0), u(y1)):
        t = (y - u(y0)) / max(1, u(y1) - u(y0))
        gd.line((0, y, M, y), fill=int(255 * t))
    return Image.composite(Image.new("RGBA", (M, M), c2),
                           Image.new("RGBA", (M, M), c1), g)


def line(d, p, q, w, fill):
    d.line([(u(p[0]), u(p[1])), (u(q[0]), u(q[1]))], fill=fill, width=u(w))
    for c in (p, q):
        d.ellipse((u(c[0] - w / 2), u(c[1] - w / 2),
                   u(c[0] + w / 2), u(c[1] + w / 2)), fill=fill)


def arrow_arc(d, cx, cy, r, a0, a1, w, head, fill):
    """Clockwise arc from a0 to a1 degrees with an arrowhead at a1."""
    d.arc((u(cx - r), u(cy - r), u(cx + r), u(cy + r)),
          a0, a1, fill=fill, width=u(w))
    # round the tail
    t0 = math.radians(a0)
    tx, ty = cx + r * math.cos(t0), cy + r * math.sin(t0)
    d.ellipse((u(tx - w / 2), u(ty - w / 2), u(tx + w / 2), u(ty + w / 2)),
              fill=fill)
    t1 = math.radians(a1)
    px, py = cx + r * math.cos(t1), cy + r * math.sin(t1)
    nx, ny = math.cos(t1), math.sin(t1)            # radial
    tx_, ty_ = -math.sin(t1), math.cos(t1)         # clockwise tangent
    tip = (px + tx_ * head * 1.05, py + ty_ * head * 1.05)
    b1 = (px + nx * head * 0.95, py + ny * head * 0.95)
    b2 = (px - nx * head * 0.95, py - ny * head * 0.95)
    d.polygon([(u(tip[0]), u(tip[1])), (u(b1[0]), u(b1[1])),
               (u(b2[0]), u(b2[1]))], fill=fill)


def draw():
    mask = shape_mask()
    img = diagonal(hexc("#3ED8F4"), hexc("#1668D8"), mid=hexc("#C8F6FF"))

    # Straps. Translucent white, the way the stock icons treat secondary
    # parts (the calendar's header, the weather cloud).
    for box in ((372, 70, 652, 330), (372, 694, 652, 954)):
        put(img, hexc("#FFFFFF", 78), rrect(box, 60), sh=False)

    # Case: a cream disc with a thin lighter rim, the stock "paper" colour.
    cx, cy, R = 512, 512, 262
    case = disc(cx, cy, R)
    put(img, vgrad_full(hexc("#FFFDE8"), hexc("#EFE8BE"), cy - R, cy + R),
        case, dy=20, blur=30, alpha=95)
    # inner face, a touch warmer so the case reads as a bezel
    face = disc(cx, cy, R - 34)
    put(img, vgrad_full(hexc("#FBF6D6"), hexc("#F3EBC4"), cy - R, cy + R),
        face, sh=False)

    layer = Image.new("RGBA", (M, M), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    # hour ticks at 12, 3, 6, 9
    tick = hexc("#7C8FA0")
    for k in range(4):
        a = math.radians(k * 90 - 90)
        r0, r1 = R - 92, R - 62
        line(d, (cx + r0 * math.cos(a), cy + r0 * math.sin(a)),
             (cx + r1 * math.cos(a), cy + r1 * math.sin(a)), 17, tick)
    # hands: the accent colour, long minute hand up, hour hand to ~4
    hand = hexc("#FF8A1F")
    line(d, (cx, cy), (cx, cy - 160), 26, hand)
    a = math.radians(40)
    line(d, (cx, cy), (cx + 108 * math.cos(a), cy + 108 * math.sin(a)),
         26, hand)
    d.ellipse((u(cx - 24), u(cy - 24), u(cx + 24), u(cy + 24)), fill=hand)
    img.alpha_composite(layer)

    # Sync badge, bottom right, inside the round corner.
    bx, by, br = 738, 738, 158
    badge = disc(bx, by, br)
    put(img, vgrad_full(hexc("#FFB04A"), hexc("#F0581A"), by - br, by + br),
        badge, dy=18, blur=26, alpha=110)
    layer = Image.new("RGBA", (M, M), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    white = hexc("#FFFFFF")
    arrow_arc(d, bx, by, 84, 205, 335, 30, 40, white)
    arrow_arc(d, bx, by, 84, 25, 155, 30, 40, white)
    img.alpha_composite(layer)

    img.putalpha(ImageChops.multiply(img.split()[3], mask))
    return img


def main():
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "icons")
    master = draw()
    if "--preview" in sys.argv:
        master.resize((512, 512), Image.LANCZOS).save(sys.argv[-1] if
                                                    sys.argv[-1].endswith(".png")
                                                    else "preview.png")
        return
    for s in SIZES:
        d = os.path.join(out, "%dx%d" % (s, s))
        os.makedirs(d, exist_ok=True)
        master.resize((s, s), Image.LANCZOS).save(
            os.path.join(d, "harbour-suuntosync.png"), optimize=True)
        print("wrote", d)


if __name__ == "__main__":
    main()
