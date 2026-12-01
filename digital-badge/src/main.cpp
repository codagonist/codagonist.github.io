#include <Arduino.h>
#include <SPI.h>
#include <xpt2046.h>
#include "core/display.h"

Display display;

// Touch: SCLK 1, MISO 4, MOSI 3, CS 2, IRQ 9
XPT2046 touch(SPI, 2, 9);

// Beschikbare applicaties
const int APP_COUNT = 2;
int appIndex = 0;

// Touchstatus
bool touchHandled = false;
int activeSide = 0;

bool appOpen = false;


void setup()
{
    // Enable power circuit
    pinMode(14, OUTPUT);
    digitalWrite(14, HIGH);

    // Enable battery power
    pinMode(10, OUTPUT);
    digitalWrite(10, HIGH);

    display.begin();
    display.showHomeScreen(appIndex);

    SPI.begin(1, 4, 3, 2);

    touch.begin(240, 320);
    touch.setCal(150, 1800, 120, 1800, 240, 320);
    touch.setRotation(1);
}


void loop()
{
    bool isPressed = touch.pressed();

    // Verwerk een aanraking maar één keer
    if (isPressed && !touchHandled)
    {
        int x = touch.X();

        if (appOpen)
        {
            // Terug naar de launcher
            appOpen = false;
            display.showHomeScreen(appIndex);
        }
        else if (x < 48)
        {
            // Links: vorige applicatie
            appIndex = (appIndex + APP_COUNT - 1) % APP_COUNT;
            activeSide = -1;

            display.showHomeScreen(appIndex);
            display.showTouchFeedback(true, true);
        }
        else if (x >= 272)
        {
            // Rechts: volgende applicatie
            appIndex = (appIndex + 1) % APP_COUNT;
            activeSide = 1;

            display.showHomeScreen(appIndex);
            display.showTouchFeedback(false, true);
        }
        else if (appIndex == 1)
        {
            // Open Wandelgekkies
            appOpen = true;
            display.showWandelgekkiesScreen();
        }

        touchHandled = true;
    }

    // Bij loslaten de aanraakstrook herstellen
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
