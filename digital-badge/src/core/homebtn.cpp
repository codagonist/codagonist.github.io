#include "homebtn.h"
#include <Arduino.h>
#include "../config.h"

bool homeButtonPressed()
{
    static bool inited = false, wasDown = false;
    static uint32_t changedAt = 0;
    if (!inited) {
        pinMode(PIN_BTN_HOME, INPUT_PULLUP);   // pressed = LOW
        inited = true;
    }
    bool down = digitalRead(PIN_BTN_HOME) == LOW;
    if (down == wasDown || millis() - changedAt < 30) return false;   // no change, or still bouncing
    changedAt = millis();
    wasDown = down;
    return down;                                                      // only the press, not the release
}
