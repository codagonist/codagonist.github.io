#include "power.h"
#include <Arduino.h>
#include "../config.h"
#include "backlight.h"

void powerUpdate()
{
    static uint32_t pressedAt = 0;
    static bool inited = false;
    if (!inited) {
        pinMode(PIN_BTN_PWR, INPUT);      // the board has its own pull resistor; pressed = HIGH (LilyGo: OneButton(21, false, false))
        inited = true;
    }
    if (digitalRead(PIN_BTN_PWR) != HIGH) { pressedAt = 0; return; }
    if (!pressedAt) pressedAt = millis();
    if (millis() - pressedAt < POWER_OFF_HOLD_MS) return;

    backlightOff();                       // dark first, so it also looks off on USB
    digitalWrite(PIN_PWR_ON, LOW);        // releases the power latch: board dies on battery
}
