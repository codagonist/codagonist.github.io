#include <Arduino.h>
#include "battery.h"
#include "config.h"

// Typical single-cell LiPo discharge curve: {millivolts, percent}, high to low.
static const int CURVE[][2] = {
    {4200, 100}, {4110, 90}, {4020, 80}, {3950, 70}, {3870, 60},
    {3840, 50}, {3800, 40}, {3770, 30}, {3730, 20}, {3690, 10}, {3600, 5}, {3300, 0},
};
static const int CHARGING_MV = 4200;
static const int POINTS = sizeof(CURVE) / sizeof(CURVE[0]);

static int batteryMv()
{
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BAT_ADC);   // calibrated; averaged against noise
    return sum / 16 * 2;                                                      // board divides the battery voltage by 2
}

// ponytail: no USB-detect pin known; a pin above a full cell's rest voltage means the charger is lifting it.
// A full, unplugged cell can read this high too (shows the bolt wrongly, harmless).
bool batteryCharging() { return batteryMv() >= CHARGING_MV; }

int batteryPercent()
{
    int mv = batteryMv();

    if (mv >= CURVE[0][0]) return 100;
    for (int i = 1; i < POINTS; i++) {
        if (mv >= CURVE[i][0]) {                                              // interpolate inside this segment
            int hi = CURVE[i - 1][0], lo = CURVE[i][0];
            return CURVE[i][1] + (CURVE[i - 1][1] - CURVE[i][1]) * (mv - lo) / (hi - lo);
        }
    }
    return 0;
}
