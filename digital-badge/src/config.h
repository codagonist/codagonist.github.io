#pragma once

// ---- Board pins (LilyGo T-HMI) ----
#define PIN_PWR_EN      10   // peripheral power enable
#define PIN_PWR_ON      14   // HIGH keeps the board powered when running on battery (LOW = power off), per LilyGo power_on example
#define PIN_BAT_ADC     5    // battery voltage through a /2 divider
#define PIN_BACKLIGHT   38
#define BACKLIGHT_FULL    255   // brightness while in use (0..255)
#define BACKLIGHT_DIM     25    // brightness when idle
#define BACKLIGHT_IDLE_MS 30000 // no touch for this long = dim
#define AVATAR_IDLE_MS    20000 // home screen untouched this long = show the avatar again
#define PIN_BTN_PWR     21   // ON/OFF button, readable by firmware (HIGH while pressed). BOOT button is GPIO 0.
#define PIN_BTN_HOME    0    // BOOT button (LOW while pressed), used as home button after boot
#define POWER_OFF_HOLD_MS 1500   // hold this long to switch off

// microSD slot, 1-bit SDMMC
#define PIN_SD_CMD      11
#define PIN_SD_CLK      12
#define PIN_SD_D0       13

// Touch controller (XPT2046) on its own SPI bus
#define PIN_TOUCH_SCLK  1
#define PIN_TOUCH_MISO  4
#define PIN_TOUCH_MOSI  3
#define PIN_TOUCH_CS    2
#define PIN_TOUCH_IRQ   9

// ---- Screen (portrait) ----
#define SCREEN_W        240
#define SCREEN_H        320

// Touch calibration: xmin, xmax, ymin, ymax (raw values)
#define TOUCH_CAL_XMIN  150
#define TOUCH_CAL_XMAX  1800
#define TOUCH_CAL_YMIN  120
#define TOUCH_CAL_YMAX  1800

// Launcher: left/right edge zones (px) that switch app
#define NAV_ZONE_W      40
