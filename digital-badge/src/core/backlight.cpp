#include "backlight.h"
#include <Arduino.h>
#include <lvgl.h>
#include "../config.h"

static int level = BACKLIGHT_FULL;
static bool off;

void backlightBegin()
{
    ledcAttach(PIN_BACKLIGHT, 5000, 8);       // 5 kHz, 8 bit: no visible flicker
    ledcWrite(PIN_BACKLIGHT, level);
}

void backlightUpdate()
{
    if (off) return;
    // LVGL counts time since the last touch; animations do not reset it (a screensaver still dims).
    int target = lv_disp_get_inactive_time(nullptr) > BACKLIGHT_IDLE_MS ? BACKLIGHT_DIM : BACKLIGHT_FULL;
    if (level < target) level = target;       // touch: back to full at once
    else if (level > target) level--;         // idle: fade down slowly, one step per loop
    else return;
    ledcWrite(PIN_BACKLIGHT, level);
}

bool backlightDimmed()
{
    return !off && level < BACKLIGHT_FULL;
}

void backlightOff()
{
    off = true;
    ledcWrite(PIN_BACKLIGHT, 0);
}
