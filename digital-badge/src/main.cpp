#include <Arduino.h>
#include "config.h"
#include "core/display.h"
#include "core/touch.h"
#include "core/clock.h"
#include "core/sd.h"
#include "core/power.h"
#include "core/homebtn.h"
#include "core/backlight.h"
#include "launcher.h"

void setup()
{
    pinMode(PIN_PWR_ON, OUTPUT);
    digitalWrite(PIN_PWR_ON, HIGH);

    displayBegin();
    touchBegin();
    clockBegin();
    sdBegin();
    launcherShowAvatar();
}

void loop()
{
    displayUpdate();
    backlightUpdate();
    launcherUpdate();
    powerUpdate();
    if (homeButtonPressed()) {
        lv_disp_trig_activity(NULL);     // also wakes a dimmed screen
        launcherHome();
    }
    delay(5);
}
