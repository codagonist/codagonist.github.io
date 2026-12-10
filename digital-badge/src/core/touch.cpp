#include <Arduino.h>
#include <SPI.h>
#include <xpt2046.h>
#include <lvgl.h>
#include "touch.h"
#include "config.h"
#include "backlight.h"

static XPT2046 touch(SPI, PIN_TOUCH_CS, PIN_TOUCH_IRQ);
static lv_indev_drv_t indevDrv;

// A touch that wakes the dimmed screen only wakes it: LVGL is told "not pressed" until the finger lifts, so the tap
// does not also turn a page or close an app. We reset LVGL's idle timer ourselves, because it only counts presses it sees.
static void readCb(lv_indev_drv_t *, lv_indev_data_t *d)
{
    static bool wasPressed, swallow;
    bool pressed = touch.pressed();
    if (pressed && !wasPressed && backlightDimmed()) swallow = true;
    if (!pressed) swallow = false;
    wasPressed = pressed;

    if (pressed && swallow) lv_disp_trig_activity(nullptr);
    if (pressed && !swallow) {
        d->state = LV_INDEV_STATE_PR;
        d->point.x = touch.X();
        d->point.y = touch.Y();
    } else {
        d->state = LV_INDEV_STATE_REL;
    }
}

void touchSetLandscape(bool landscape)
{
    touch.setRotation(landscape ? 1 : 0);
}

void touchBegin()
{
    SPI.begin(PIN_TOUCH_SCLK, PIN_TOUCH_MISO, PIN_TOUCH_MOSI, PIN_TOUCH_CS);
    touch.begin(SCREEN_W, SCREEN_H);
    touch.setCal(TOUCH_CAL_XMIN, TOUCH_CAL_XMAX, TOUCH_CAL_YMIN, TOUCH_CAL_YMAX, SCREEN_W, SCREEN_H);
    touch.setRotation(0);

    lv_indev_drv_init(&indevDrv);
    indevDrv.type = LV_INDEV_TYPE_POINTER;
    indevDrv.read_cb = readCb;
    indevDrv.long_press_time = 900;        // ms; holding the screen this long leaves the business card
    lv_indev_drv_register(&indevDrv);
}
