#!/usr/bin/env python3
"""Turn a photo/crop of a white logo on a dark background into an 8-bit alpha mask
(soft edges) for LVGL, plus a preview PNG on the app's yellow.

Usage: make_logo.py SRC.png OUT_PREVIEW.png [OUT_C_FILE]
Needs: pip install Pillow numpy   (kept out of the repo on purpose)

Regenerate the Wandelgekkies logo (run from the project root, preview goes to /tmp):
  python3 tools/make_logo.py assets/wandelgekkies_logo_source.png /tmp/logo_preview.png \\
      src/apps/wandelgekkies/wandelgekkies_logo.c
"""
import sys
import numpy as np
from PIL import Image
from lvgl_img import write_alpha_c

TARGET_W = 300            # logo width on the 320x240 landscape screen
LO, HI = 0.45, 0.80       # brightness range mapped to alpha 0..1 (tune if fabric texture shows)
BG = (253, 175, 15)       # #fdaf0f

src, preview = sys.argv[1], sys.argv[2]
rgb = np.asarray(Image.open(src).convert("RGB"), dtype=np.float32) / 255
v = rgb.min(axis=2)       # white = all channels high; green fabric = red/blue low
a = np.clip((v - LO) / (HI - LO), 0, 1)
a = a * a * (3 - 2 * a)   # smoothstep: kills faint texture, keeps edges soft

ys, xs = np.where(a > 0.5)
a = a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]   # crop to logo
img = Image.fromarray((a * 255).astype(np.uint8))
h = round(img.height * TARGET_W / img.width)
img = img.resize((TARGET_W, h), Image.LANCZOS)
alpha = np.asarray(img, dtype=np.float32) / 255

out = np.empty((h, TARGET_W, 3), np.float32)
out[:] = BG
out = out * (1 - alpha[..., None]) + 255 * alpha[..., None]
Image.fromarray(out.astype(np.uint8)).save(preview)
print(f"logo {TARGET_W}x{h}, {TARGET_W*h} bytes")

if len(sys.argv) > 3:
    write_alpha_c(sys.argv[3], "wandelgekkies_logo", img, "tools/make_logo.py")
