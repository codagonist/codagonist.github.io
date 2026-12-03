#!/usr/bin/env python3
"""Build the generated fonts in src/fonts/:
  clock_font.c   Montserrat Light, 64 px, digits, ':' and '-' only (home-screen clock)
  pixel_*.c      Pixelify Sans (Visitekaartje app), printable ASCII plus a middle dot, in 3 sizes

Run from the project root:  python3 tools/make_fonts.py
Needs: pip install fonttools   and Node (uses `npx lv_font_conv`, downloaded on first run)
Other text uses LVGL's built-in Montserrat sizes (see LV_FONT_MONTSERRAT_* in include/lv_conf.h).
"""
import subprocess, tempfile, os

SRC = "assets/fonts/Montserrat[wght].ttf"
with tempfile.TemporaryDirectory() as tmp:
    light = os.path.join(tmp, "Montserrat-Light.ttf")
    subprocess.run(["python3", "-m", "fontTools.varLib.instancer", SRC, "wght=300", "-o", light], check=True)
    subprocess.run(["npx", "-y", "lv_font_conv", "--font", light, "-r", "0x2D", "-r", "0x30-0x3A", "--size", "64", "--bpp", "4",
                    "--format", "lvgl", "--no-compress", "--lv-include", "lvgl.h",
                    "-o", "src/fonts/clock_font.c"], check=True)

# Pixelify Sans: static fonts, used as they are.
for name, ttf, size in (("pixel_28", "PixelifySans-Bold.ttf", 28), ("pixel_20", "PixelifySans-Medium.ttf", 20),
                        ("pixel_16", "PixelifySans-Medium.ttf", 16)):
    subprocess.run(["npx", "-y", "lv_font_conv", "--font", "assets/fonts/" + ttf, "-r", "0x20-0x7E", "-r", "0xB7",
                    "--size", str(size), "--bpp", "4", "--format", "lvgl", "--no-compress", "--lv-include", "lvgl.h",
                    "--lv-font-name", name, "-o", f"src/fonts/{name}.c"], check=True)
