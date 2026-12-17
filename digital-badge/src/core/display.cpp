#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_lcd_panel_io.h>
#include "display.h"
#include "backlight.h"
#include "config.h"

// TFT_eSPI only starts the panel (init commands, black screen). After that the 8 data pins go to the ESP32-S3's LCD
// peripheral, which sends pixels with DMA: much faster, and LVGL draws the next strip while the last one is sent.
static const uint32_t PIXEL_CLOCK_HZ = 16000000;   // bytes per second on the bus; lower to 10 MHz if pixels look garbled
static const int      BUF_LINES      = 40;

static lv_disp_draw_buf_t drawBuf;
static lv_disp_drv_t dispDrv;
static esp_lcd_panel_io_handle_t io;

static bool transferDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *)
{
    lv_disp_flush_ready(&dispDrv);
    return false;
}

static void flush(lv_disp_drv_t *, const lv_area_t *a, lv_color_t *px)
{
    const uint8_t cols[] = {(uint8_t)(a->x1 >> 8), (uint8_t)a->x1, (uint8_t)(a->x2 >> 8), (uint8_t)a->x2};
    const uint8_t rows[] = {(uint8_t)(a->y1 >> 8), (uint8_t)a->y1, (uint8_t)(a->y2 >> 8), (uint8_t)a->y2};
    esp_lcd_panel_io_tx_param(io, TFT_CASET, cols, sizeof(cols));   // waits until the previous pixels are out
    esp_lcd_panel_io_tx_param(io, TFT_PASET, rows, sizeof(rows));
    esp_lcd_panel_io_tx_color(io, TFT_RAMWR, px, lv_area_get_size(a) * sizeof(lv_color_t));   // returns at once
}

static void busBegin()
{
    esp_lcd_i80_bus_config_t bus = {};
    bus.dc_gpio_num = TFT_DC;
    bus.wr_gpio_num = TFT_WR;
    bus.clk_src = LCD_CLK_SRC_DEFAULT;
    const int data[] = {TFT_D0, TFT_D1, TFT_D2, TFT_D3, TFT_D4, TFT_D5, TFT_D6, TFT_D7};
    for (int i = 0; i < 8; i++) bus.data_gpio_nums[i] = data[i];
    bus.bus_width = 8;
    bus.max_transfer_bytes = SCREEN_H * BUF_LINES * sizeof(lv_color_t);
    esp_lcd_i80_bus_handle_t handle;
    ESP_ERROR_CHECK(esp_lcd_new_i80_bus(&bus, &handle));

    esp_lcd_panel_io_i80_config_t cfg = {};
    cfg.cs_gpio_num = TFT_CS;
    cfg.pclk_hz = PIXEL_CLOCK_HZ;
    cfg.trans_queue_depth = 4;
    cfg.on_color_trans_done = transferDone;
    cfg.lcd_cmd_bits = 8;
    cfg.lcd_param_bits = 8;
    cfg.dc_levels.dc_data_level = 1;       // the other levels are 0
    cfg.flags.swap_color_bytes = 1;        // the panel wants the high byte first
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i80(handle, &cfg, &io));
}

void displaySetLandscape(bool landscape)
{
    const uint8_t madctl = landscape ? TFT_MAD_MX | TFT_MAD_MV | TFT_MAD_COLOR_ORDER : TFT_MAD_COLOR_ORDER;   // as TFT_eSPI rotation 1 / 0
    esp_lcd_panel_io_tx_param(io, TFT_MADCTL, &madctl, 1);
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

    TFT_eSPI tft;
    tft.begin();
    tft.setRotation(0);
    tft.fillScreen(TFT_BLACK);   // no white flash before the first frame
    busBegin();

    lv_init();
    lv_log_register_print_cb([](const char *msg) { Serial.print(msg); });   // LVGL warnings over USB serial
    const size_t bytes = SCREEN_W * BUF_LINES * sizeof(lv_color_t);         // two strips: one is drawn while one is sent
    lv_color_t *buf1 = (lv_color_t *)esp_lcd_i80_alloc_draw_buffer(io, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    lv_color_t *buf2 = (lv_color_t *)esp_lcd_i80_alloc_draw_buffer(io, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    lv_disp_draw_buf_init(&drawBuf, buf1, buf2, SCREEN_W * BUF_LINES);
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
