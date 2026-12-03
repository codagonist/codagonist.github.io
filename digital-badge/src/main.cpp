#include <Arduino.h>
#include <SPI.h>
#include <xpt2046.h>
#include "config.h"
#include "core/display.h"

Display display;

XPT2046 touch(SPI, PIN_TOUCH_CS, PIN_TOUCH_IRQ);

const int APP_COUNT = 2;
int appIndex = 0;

bool touchHandled = false;
int activeSide = 0;
bool appOpen = false;

void setup()
{
    pinMode(PIN_PWR_ON, OUTPUT);
    digitalWrite(PIN_PWR_ON, HIGH);

    pinMode(PIN_PWR_EN, OUTPUT);
    digitalWrite(PIN_PWR_EN, HIGH);

    display.begin();
    display.showHomeScreen(appIndex);

    SPI.begin(PIN_TOUCH_SCLK, PIN_TOUCH_MISO, PIN_TOUCH_MOSI, PIN_TOUCH_CS);

    touch.begin(SCREEN_W, SCREEN_H);
    touch.setCal(TOUCH_CAL_XMIN, TOUCH_CAL_XMAX, TOUCH_CAL_YMIN, TOUCH_CAL_YMAX, SCREEN_W, SCREEN_H);
    touch.setRotation(0);
}

void loop()
{
    bool isPressed = touch.pressed();

    if (isPressed && !touchHandled)
    {
        int x = touch.X();

        if (appOpen)
        {
            appOpen = false;
            display.showHomeScreen(appIndex);
        }
        else if (x < NAV_ZONE_W)
        {
            appIndex = (appIndex + APP_COUNT - 1) % APP_COUNT;
            activeSide = -1;

            display.showHomeScreen(appIndex);
            display.showTouchFeedback(true, true);
        }
        else if (x >= SCREEN_W - NAV_ZONE_W)
        {
            appIndex = (appIndex + 1) % APP_COUNT;
            activeSide = 1;

            display.showHomeScreen(appIndex);
            display.showTouchFeedback(false, true);
        }
        else if (appIndex == 1)
        {
            appOpen = true;
            display.showWandelgekkiesScreen();
        }

        touchHandled = true;
    }

    if (!isPressed && touchHandled)
    {
        if (activeSide != 0)
        {
            display.showTouchFeedback(activeSide == -1, false);
        }

        activeSide = 0;
        touchHandled = false;
    }

    delay(20);
}
