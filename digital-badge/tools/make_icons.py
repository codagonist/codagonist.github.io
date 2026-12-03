#!/usr/bin/env python3
"""Generate the two home-screen icons as 8-bit alpha images (drawn in one ink colour by LVGL).

Run from the project root:  python3 tools/make_icons.py
Needs: pip install Pillow numpy
  - visitekaartje: ID-card icon, drawn here (smooth, 4x supersampled)
  - wandelgekkies: the two footprints cut out of assets/wandelgekkies_logo_source.png, native size (no enlarging)
"""
import numpy as np
from PIL import Image, ImageDraw
from lvgl_img import write_alpha_c

S = 4  # supersampling for the drawn card


def card():
    w, h = 84, 56
    im = Image.new("L", (w * S, h * S), 0)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([1 * S, 1 * S, (w - 2) * S, (h - 2) * S], radius=8 * S, outline=255, width=3 * S)
    d.ellipse([14 * S, 14 * S, 30 * S, 30 * S], fill=255)                                   # head
    d.rounded_rectangle([10 * S, 34 * S, 34 * S, 41 * S], radius=3 * S, fill=255)           # shoulders
    for y0, x1 in [(17, 72), (26, 72), (35, 58)]:                                          # text lines
        d.rounded_rectangle([42 * S, y0 * S, x1 * S - 8 * S, (y0 + 3) * S], radius=S, fill=255)
    return im.resize((w, h), Image.LANCZOS)


def feet():
    rgb = np.asarray(Image.open("assets/wandelgekkies_logo_source.png").convert("RGB"), dtype=np.float32) / 255
    a = np.clip((rgb.min(axis=2) - 0.45) / 0.35, 0, 1)
    a = a * a * (3 - 2 * a)
    h, w = a.shape
    y0 = int(h * 0.62)
    ys, xs = np.where(a[y0:, : int(w * 0.40)] > 0.5)           # bottom-left blob of the logo
    y1, x1, x0 = y0 + ys.max(), xs.max(), xs.min()
    y0 = y0 + ys.min()
    c = a[y0:y1 + 1, x0:x1 + 1].copy()
    c[:9, 113:] = 0                                              # start of the dashed line
    c[:6, :30] = 0                                               # bottom of the 'W'
    ys, xs = np.where(c > 0.5)
    c = c[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    return Image.fromarray((c * 255).astype(np.uint8))


if __name__ == "__main__":
    write_alpha_c("src/apps/visitekaartje/visitekaartje_icon.c", "visitekaartje_icon", card(), "tools/make_icons.py")
    f = feet()
    write_alpha_c("src/apps/wandelgekkies/wandelgekkies_icon.c", "wandelgekkies_icon", f, "tools/make_icons.py")
    print("card 84x56, feet", f.size)
