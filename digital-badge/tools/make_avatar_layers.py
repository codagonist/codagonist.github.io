#!/usr/bin/env python3
"""Build the full-screen avatar layers (src/apps/avatar/avatar_art.{c,h}) from assets/avatar_<mood>.png.

  body          shoulders and hoodie of the neutral picture (moves when breathing)
  head, chin    head (solid) and beard (with alpha), drawn on top with their own movement
  face_<mood>   brows-to-mouth patch per mood, drawn on the head
  eyes_<pose>   eye strip: half closed, closed, looking left, looking right
  glint_<n>     sheen sweeping over the glasses
  heart, zzz    floating icons

The head moves at most 2 px against the body, so the body can stay the complete picture: what peeks out behind
the head is the same head.

Run from the project root:  python3 tools/make_avatar_layers.py [preview.gif]
Needs: pip install pillow numpy
"""
import sys
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont


HOODIE = (1.9, 0.45, 0.7)            # bordeaux: each hoodie pixel keeps its brightness, times these r, g, b factors
OUT = "src/apps/avatar/avatar_art"
W, H = 240, 320
BODY_TOP = 180                       # above this row the body is hidden behind the head: not stored, not redrawn
EXTRA = 6                            # extra rows under the body, for bigger breaths and the happy hop
PAD = 2                              # black rows above the picture, so the body can rise without a gap at the bottom
ART_BOX = (14, 14, 499, 496)         # visible part of the 512 x 512 sources
MOODS = ["neutral", "happy", "surprised", "angry", "tired", "sleep"]

# All coordinates below are pixels on the 240 x 322 canvas.
# Head + beard outline: generous at the sides (the source's own transparency cuts it there), exact along the jaw.
HEAD_POLY = [(30, 0), (210, 0), (210, 130), (192, 150), (187, 184), (176, 204), (164, 222), (152, 236), (136, 241),
             (104, 241), (88, 235), (76, 222), (64, 204), (54, 188), (48, 150), (30, 130)]
FACE_RECT = (52, 68, 188, 206)       # x0, y0, x1, y1
EYES_RECT = (64, 97, 178, 119)
EYE_OPENINGS = [(73, 102, 102, 115), (138, 102, 167, 115)]     # ellipses in which the irises may move
DART_PX = 3
LENSES = [[(60, 97), (110, 97), (103, 126), (66, 128), (59, 115)], [(132, 97), (182, 97), (181, 119), (174, 128), (139, 126)]]
GLINT_RECT = (58, 95, 184, 130)
GLINT_FRAMES = 4

HEART = ["0110110", "1111111", "1111111", "0111110", "0011100", "0001000"]
ZZZ = ["11111", "00010", "00100", "01000", "11111"]


def recolour_hoodie(img, k=1.0):
    """Navy hoodie -> HOODIE colour, keeping each pixel's brightness. Skin, beard and the blue outline stay.
    k = scale of img relative to the 240 x 320 avatar canvas (the exclusions below are in that canvas's pixels)."""
    a = np.asarray(img).copy()
    r, g, b = (a[..., i].astype(float) for i in range(3))
    lum = 0.3 * r + 0.59 * g + 0.11 * b
    hood = (b >= r - 2) & (b < 110) & (lum < 110)
    hood[:int(184 * k)] = False                 # glasses and eyes are above the collar
    cx = img.width / 2                                              # head is centred
    hood[:int(239 * k), int(cx - 40 * k):int(cx + 41 * k)] = False   # beard
    for i in range(3):
        a[..., i] = np.where(hood, np.clip(lum * HOODIE[i], 0, 255), a[..., i])
    return Image.fromarray(a)


def picture(mood):
    """One source -> RGBA canvas, 240 x 322: scaled to 320 high, centred (shoulders cropped)."""
    a = Image.open(f"assets/avatar_{mood}.png").convert("RGBA").crop(ART_BOX)
    a = a.resize((round(a.width * H / a.height), H), Image.LANCZOS)
    c = Image.new("RGBA", (W, H + PAD))
    c.alpha_composite(a, (0, PAD), ((a.width - W) // 2, 0))
    return recolour_hoodie(c) if HOODIE else c


def on_black(img):
    return Image.alpha_composite(Image.new("RGBA", img.size, (0, 0, 0, 255)), img).convert("RGB")


def build():
    """All images as {name: (PIL image, x, y)}; RGB = opaque, RGBA = with alpha."""
    pics = {m: picture(m) for m in MOODS}
    flat = {m: on_black(p) for m, p in pics.items()}
    base = flat["neutral"]
    # stretch a hoodie row over the dark bottom edge and the spare rows, so no black line shows when the body rises
    body = base.crop((0, 0, W, H + PAD + EXTRA))
    edge = H + PAD - 9
    body.paste(body.crop((0, edge, W, edge + 1)).resize((W, body.height - edge)), (0, edge))
    layers = {"body": (body.crop((0, BODY_TOP, W, body.height)), 0, BODY_TOP)}

    mask = Image.new("L", base.size)
    ImageDraw.Draw(mask).polygon(HEAD_POLY, fill=255)
    head = base.convert("RGBA")          # colours of the flat picture, so blending it over itself changes nothing
    head.putalpha(ImageChops.multiply(pics["neutral"].getchannel("A").point(lambda v: 255 if v > 8 else 0), mask))
    # Above BODY_TOP the neutral picture is only head on black, so it is stored solid: LVGL draws that much faster.
    layers["head"] = (base.crop((0, 0, W, BODY_TOP)), 0, 0)
    y1 = head.getchannel("A").getbbox()[3]
    cx0, _, cx1, _ = head.crop((0, BODY_TOP, W, y1)).getchannel("A").getbbox()
    layers["chin"] = (head.crop((cx0, BODY_TOP, cx1, y1)), cx0, BODY_TOP)

    # face patches: the mood's face blended into the neutral one with a soft border, so no seam shows
    fx0, fy0, fx1, fy1 = FACE_RECT
    soft = Image.new("L", base.size)
    ImageDraw.Draw(soft).rounded_rectangle((fx0 + 5, fy0 + 5, fx1 - 6, fy1 - 6), radius=30, fill=255)
    soft = soft.filter(ImageFilter.GaussianBlur(2.5))
    faces = {m: Image.composite(flat[m], base, soft) for m in MOODS}
    for m in MOODS[1:]:
        layers[f"face_{m}"] = (faces[m].crop(FACE_RECT), fx0, fy0)

    # eye strips
    ex, ey = EYES_RECT[:2]
    layers["eyes_half"] = (faces["tired"].crop(EYES_RECT), ex, ey)
    layers["eyes_closed"] = (faces["sleep"].crop(EYES_RECT), ex, ey)
    openings = Image.new("L", base.size)
    for box in EYE_OPENINGS:
        ImageDraw.Draw(openings).ellipse(box, fill=255)
    for name, dx in (("eyes_left", -DART_PX), ("eyes_right", DART_PX)):
        moved = ImageChops.offset(base, dx, 0)
        layers[name] = (Image.composite(moved, base, openings).crop(EYES_RECT), ex, ey)

    # glint: a diagonal white band at GLINT_FRAMES positions, only on the glass
    gx0, gy0, gx1, gy1 = GLINT_RECT
    glass = Image.new("L", base.size)
    for poly in LENSES:
        ImageDraw.Draw(glass).polygon(poly, fill=255)
    for i in range(GLINT_FRAMES):
        band = Image.new("L", base.size)
        x = gx0 + 10 + i * (gx1 - gx0 - 10) // GLINT_FRAMES
        d = ImageDraw.Draw(band)
        d.line((x + 12, gy0, x - 8, gy1), fill=150, width=7)
        d.line((x + 24, gy0, x + 4, gy1), fill=90, width=3)
        g = Image.new("RGBA", base.size, (255, 255, 255, 0))
        g.putalpha(ImageChops.multiply(band, glass))
        layers[f"glint_{i}"] = (g.crop(GLINT_RECT), gx0, gy0)

    for name, rows, scale, colour in (("heart", HEART, 3, (255, 77, 109)), ("zzz", ZZZ, 3, (189, 243, 255))):
        a = Image.new("L", (len(rows[0]), len(rows)))
        a.putdata([255 * int(c) for row in rows for c in row])
        a = a.resize((a.width * scale, a.height * scale), Image.NEAREST)
        icon = Image.new("RGBA", a.size, colour)
        icon.putalpha(a)
        layers[name] = (icon, 0, 0)

    # check: body + head at rest must be exactly the flat neutral picture
    rest = base.copy()
    for name in ("head", "chin"):
        img, x, y = layers[name]
        rest.paste(img, (x, y), img if img.mode == "RGBA" else None)
    diff = max(hi for _, hi in ImageChops.difference(rest, base).getextrema())
    assert diff <= 1, f"head layer does not line up (off by {diff})"
    return layers


def c_image(name, img):
    """One image as LVGL 8 data: RGB565, plus an alpha byte per pixel for RGBA."""
    a = np.asarray(img).astype(np.uint16)
    v = ((a[..., 0] >> 3) << 11) | ((a[..., 1] >> 2) << 5) | (a[..., 2] >> 3)
    parts = [v & 0xFF, v >> 8] + ([a[..., 3]] if img.mode == "RGBA" else [])
    data = np.stack(parts, axis=-1).astype(np.uint8).tobytes()      # LV_COLOR_16_SWAP is 0: low byte first
    cf = "LV_IMG_CF_TRUE_COLOR_ALPHA" if img.mode == "RGBA" else "LV_IMG_CF_TRUE_COLOR"
    rows = ",\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 24]) for i in range(0, len(data), 24))
    return f'''static const uint8_t {name}_map[] = {{
{rows}
}};
const lv_img_dsc_t {name} = {{
    .header = {{ .cf = {cf}, .always_zero = 0, .reserved = 0, .w = {img.width}, .h = {img.height} }},
    .data_size = {len(data)},
    .data = {name}_map,
}};
''', len(data)


def write(layers):
    c, h, total = [], [], 0
    for name, (img, x, y) in layers.items():
        code, size = c_image(f"av_{name}", img)
        total += size
        c.append(code)
        h.append(f"extern const lv_img_dsc_t av_{name};\n#define AV_{name.upper()}_X {x}\n#define AV_{name.upper()}_Y {y}\n")
    note = "// Generated by tools/make_avatar_layers.py - do not edit.\n"
    open(OUT + ".c", "w").write(note + '#include "avatar_art.h"\n\n' + "\n".join(c))
    open(OUT + ".h", "w").write(note + f'#pragma once\n#include "lvgl.h"\n\n#define AV_PAD {PAD}\n\n'
                                '#ifdef __cplusplus\nextern "C" {\n#endif\n\n' + "\n".join(h) + "\n#ifdef __cplusplus\n}\n#endif\n")
    print(f"{len(layers)} images, {total} bytes")


def preview(layers, path):
    """Animated GIF (2x) that roughly plays what the badge will do, to judge the look before flashing."""
    font = ImageFont.truetype("assets/fonts/PixelifySans-Medium.ttf", 20)
    small = ImageFont.truetype("assets/fonts/PixelifySans-Medium.ttf", 16)
    frames = []
    STEP = 50                                          # ms per frame

    def lift(t, px):                                   # eased 0..-px..0 once per breath
        p = (t % 4400) / 4400
        return -round(px * (1 - np.cos(2 * np.pi * p)) / 2)

    # (duration ms, face, eye script {from ms: pose}, text)
    scenes = [
        (4400, "neutral", {1200: "half", 1250: "closed", 1350: "half", 1400: None, 2200: "left", 3000: None, 3300: "right", 3900: None}, "Hi there! :-)"),
        (900, "neutral", {}, "Hi there! :-)"),         # glint plays here
        (1600, "happy", {}, "Nice to meet you!"),
        (1200, "surprised", {}, "Oh! Hello!"),
        (1600, "angry", {}, "Stop poking me."),
        (1800, "tired", {600: "closed", 750: None}, "Long day..."),
        (2400, "sleep", {}, "Zzz..."),
    ]
    now = 0
    for n, (length, mood, eyes, text) in enumerate(scenes):
        for t in range(0, length, STEP):
            body_dy, head_dy = lift(now, 4), lift(now - 150, 2)
            if mood == "happy" and t < 300:
                body_dy -= 3; head_dy -= 3
            s = Image.new("RGB", (W, H))

            def put(name, x=None, y=None, dy=0):
                img, lx, ly = layers[name]
                s.paste(img, (lx if x is None else x, (ly if y is None else y) - PAD + dy), img if img.mode == "RGBA" else None)

            put("body", dy=body_dy)
            put("head", dy=head_dy)
            put("chin", dy=head_dy)
            if mood != "neutral":
                put(f"face_{mood}", dy=head_dy)
            pose = None
            for at, p in eyes.items():
                if t >= at:
                    pose = p
            if pose:
                put(f"eyes_{pose}", dy=head_dy)
            if n == 1 and 200 <= t < 200 + 4 * 70:
                put(f"glint_{(t - 200) // 70}", dy=head_dy)
            if mood == "happy":
                for k, x in enumerate((14, 205)):
                    put("heart", x=x, y=120 - t // 20 + k * 30)
            if mood == "sleep":
                for k in range(3):
                    age = (t + k * 500) % 1500
                    put("zzz", x=188 + age // 60, y=80 - age // 25)
            d = ImageDraw.Draw(s)
            by = 252 + round(2 * np.sin(now / 700))
            d.rectangle((20, by, 219, by + 58), fill=(0, 0, 0), outline=(34, 211, 238), width=2)
            d.polygon([(110, by + 1), (120, by - 9), (130, by + 1)], fill=(0, 0, 0))
            d.line([(110, by), (120, by - 10), (130, by)], fill=(34, 211, 238), width=2)
            d.text((32, by + 8), text[: t // 70], font=font, fill=(189, 243, 255))
            d.text((32, by + 34), "Build \u00b7 Code \u00b7 Share", font=small, fill=(34, 211, 238))
            frames.append(s.resize((W * 2, H * 2), Image.NEAREST))
            now += STEP
    frames[0].save(path, save_all=True, append_images=frames[1:], duration=STEP, loop=0)
    print(f"preview: {path}, {len(frames)} frames")


if __name__ == "__main__":
    import os
    os.makedirs("src/apps/avatar", exist_ok=True)
    layers = build()
    write(layers)
    if len(sys.argv) > 1:
        preview(layers, sys.argv[1])
