#include <Arduino.h>
#include <TFT_eSPI.h>
#include "display.h"

#define PWR_EN_PIN 10
#define BK_LIGHT_PIN 38

TFT_eSPI tft = TFT_eSPI();

void Display::begin()
{
    pinMode(PWR_EN_PIN, OUTPUT);
    digitalWrite(PWR_EN_PIN, HIGH);

    pinMode(BK_LIGHT_PIN, OUTPUT);

    Serial.begin(115200);

    tft.begin();
    tft.setRotation(0);

    digitalWrite(BK_LIGHT_PIN, HIGH);
}

void Display::showStartupScreen()
{
    tft.fillScreen(TFT_NAVY);

    tft.setTextDatum(MC_DATUM);

    tft.setTextColor(TFT_CYAN, TFT_NAVY);
    tft.drawString("DIGITAL BADGE", 120, 115, 4);

    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString("Hello, Jeff!", 120, 165, 2);

    tft.drawFastHLine(45, 195, 150, TFT_DARKGREY);
}
