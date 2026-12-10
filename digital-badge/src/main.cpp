#include <Arduino.h>
#include "config.h"
#include "core/display.h"
#include "core/touch.h"
#include "core/clock.h"
#include "core/sd.h"
#include "launcher.h"

void setup()
{
    pinMode(PIN_PWR_ON, OUTPUT);
    digitalWrite(PIN_PWR_ON, HIGH);

    displayBegin();
    touchBegin();
    clockBegin();
    sdBegin();
    launcherShow();
}

void loop()
{
    displayUpdate();
    delay(5);
}
