#include <Arduino.h>
#include <SPI.h>
#include <xpt2046.h>
#include "core/display.h"

Display display;

// Touch: SCLK 1, MISO 4, MOSI 3, CS 2, IRQ 9
XPT2046 touch(SPI, 2, 9);

const int APP_COUNT = 2;
int appIndex = 0;

bool touchHandled = false;
int activeSide = 0;
bool appOpen = false;

void setup()
{
    pinMode(14, OUTPUT);
    digitalWrite(14, HIGH);

    pinMode(10, OUTPUT);
    digitalWrite(10, HIGH);

    display.begin();
    display.showHomeScreen(appIndex);

    SPI.begin(1, 4, 3, 2);

    touch.begin(240, 320);
    touch.setCal(150, 1800, 120, 1800, 240, 320);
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
        else if (x < 40)
        {
            appIndex = (appIndex + APP_COUNT - 1) % APP_COUNT;
            activeSide = -1;

            display.showHomeScreen(appIndex);
            display.showTouchFeedback(true, true);
        }
        else if (x >= 200)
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
