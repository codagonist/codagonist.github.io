#!/usr/bin/env python3
"""Build src/fonts/clock_font.c: Montserrat Light, 64 px, digits, ':' and '-' only (home-screen clock).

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
