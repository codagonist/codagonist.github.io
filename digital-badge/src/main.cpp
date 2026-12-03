#include <Arduino.h>
#include "config.h"
#include "core/display.h"
#include "core/touch.h"
#include "launcher.h"

void setup()
{
    pinMode(PIN_PWR_ON, OUTPUT);
    digitalWrite(PIN_PWR_ON, HIGH);

    displayBegin();
    touchBegin();
    launcherShow();
}

void loop()
{
    displayUpdate();
    delay(5);
}
