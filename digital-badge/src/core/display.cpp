#include <Arduino.h>
#include <TFT_eSPI.h>
#include "display.h"
#include "backlight.h"
#include "config.h"

static TFT_eSPI tft;
static lv_disp_draw_buf_t drawBuf;
static lv_color_t buf[SCREEN_W * 20];   // 20 lines; internal RAM, parallel bus has no DMA
static lv_disp_drv_t dispDrv;

static void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px)
{
    uint32_t w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1;
    tft.startWrite();
    tft.setAddrWindow(a->x1, a->y1, w, h);
    tft.pushColors((uint16_t *)&px->full, w * h, true);   // true = swap bytes for the panel
    tft.endWrite();
    lv_disp_flush_ready(drv);
}

void displaySetLandscape(bool landscape)
{
    tft.setRotation(landscape ? 1 : 0);
    dispDrv.hor_res = landscape ? SCREEN_H : SCREEN_W;
    dispDrv.ver_res = landscape ? SCREEN_W : SCREEN_H;
    lv_disp_drv_update(lv_disp_get_default(), &dispDrv);
}

void displayBegin()
{
    pinMode(PIN_PWR_EN, OUTPUT);
    digitalWrite(PIN_PWR_EN, HIGH);
    pinMode(PIN_BACKLIGHT, OUTPUT);
    Serial.begin(115200);

    tft.begin();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);   // no white flash before the first frame

    lv_init();
    lv_log_register_print_cb([](const char *msg) { Serial.print(msg); });   // LVGL warnings over USB serial
    lv_disp_draw_buf_init(&drawBuf, buf, nullptr, SCREEN_W * 20);
    lv_disp_drv_init(&dispDrv);
    dispDrv.hor_res = SCREEN_W;
    dispDrv.ver_res = SCREEN_H;
    dispDrv.flush_cb = flush;
    dispDrv.draw_buf = &drawBuf;
    lv_disp_drv_register(&dispDrv);

    backlightBegin();
}

void displayUpdate()
{
    lv_timer_handler();
}
