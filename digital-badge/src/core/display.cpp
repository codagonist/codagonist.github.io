#include <Arduino.h>
#include <TFT_eSPI.h>
#include "display.h"

#include "apps/wandelgekkies/wandelgekkies.h"

#define PWR_EN_PIN 10
#define BK_LIGHT_PIN 38

TFT_eSPI tft = TFT_eSPI();

// Kleuren
#define COLOR_BACKGROUND 0x091A2B
#define COLOR_PANEL      0x10283B
#define COLOR_ACCENT     0x35C5D8
#define COLOR_TEXT       0xF2F5F7
#define COLOR_MUTED      0x91A6B5
#define COLOR_DIVIDER    0x294253
#define COLOR_BATTERY    0x65D69A

void Display::begin()
{
    pinMode(PWR_EN_PIN, OUTPUT);
    digitalWrite(PWR_EN_PIN, HIGH);

    pinMode(BK_LIGHT_PIN, OUTPUT);

    Serial.begin(115200);

    tft.begin();
    tft.setRotation(1);

    digitalWrite(BK_LIGHT_PIN, HIGH);
}


void Display::showHomeScreen(int appIndex)
{
    tft.fillScreen(COLOR_BACKGROUND);

    // Topbar: tijd
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
    tft.drawString("10:08", 18, 19, 2);

    // Topbar: batterij
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(COLOR_MUTED, COLOR_BACKGROUND);
    tft.drawString("78%", 286, 19, 2);

    // Batterij-icoon
    tft.drawRoundRect(294, 11, 19, 16, 3, COLOR_MUTED);
    tft.fillRect(313, 16, 3, 6, COLOR_MUTED);
    tft.fillRect(297, 14, 12, 10, COLOR_BATTERY);

    // Scheidingslijn onder topbar
    tft.drawFastHLine(16, 38, 288, COLOR_DIVIDER);

    // Centrale applicatie-achtergrond
    tft.fillRoundRect(116, 61, 88, 82, 12, COLOR_PANEL);

    if (appIndex == 0)
    {
        // Applicatie-icoon: visitekaartje
        tft.drawRoundRect(135, 78, 50, 36, 5, COLOR_ACCENT);

        // Avatar
        tft.drawCircle(147, 91, 6, COLOR_TEXT);
        tft.drawArc(147, 105, 8, 8, 180, 360, COLOR_TEXT, COLOR_PANEL);

        // Tekstregels
        tft.drawFastHLine(160, 88, 17, COLOR_TEXT);
        tft.drawFastHLine(160, 96, 17, COLOR_MUTED);
        tft.drawFastHLine(141, 106, 38, COLOR_ACCENT);

        // Applicatienaam
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
        tft.drawString("visitekaartje", 160, 163, 4);

        // Subtekst
        tft.setTextColor(COLOR_MUTED, COLOR_BACKGROUND);
        tft.drawString("tik om te openen", 160, 188, 2);
    }
    else if (appIndex == 1)
    {
        // Applicatie-icoon: voetstappen
        tft.fillCircle(145, 96, 7, COLOR_ACCENT);
        tft.fillCircle(140, 84, 3, COLOR_ACCENT);
        tft.fillCircle(148, 82, 3, COLOR_ACCENT);
        tft.fillCircle(155, 111, 7, COLOR_ACCENT);
        tft.fillCircle(151, 99, 3, COLOR_ACCENT);
        tft.fillCircle(159, 97, 3, COLOR_ACCENT);

        // Applicatienaam
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
        tft.drawString("wandelgekkies", 160, 163, 4);

        // Subtekst
        tft.setTextColor(COLOR_MUTED, COLOR_BACKGROUND);
        tft.drawString("tik om te openen", 160, 188, 2);
    }

    // Pagina-indicator: twee applicaties
    const int dotY = 220;
    const int dotSpacing = 17;
    const int firstDotX = 151;

    for (int i = 0; i < 2; i++)
    {
        uint16_t color = (i == appIndex) ? COLOR_ACCENT : COLOR_MUTED;
        int radius = (i == appIndex) ? 4 : 3;

        tft.fillCircle(firstDotX + (i * dotSpacing), dotY, radius, color);
    }

    // Navigatiechevrons
    tft.drawLine(29, 116, 23, 122, COLOR_MUTED);
    tft.drawLine(23, 122, 29, 128, COLOR_MUTED);

    tft.drawLine(291, 116, 297, 122, COLOR_MUTED);
    tft.drawLine(297, 122, 291, 128, COLOR_MUTED);
}

void Display::showTouchFeedback(bool left, bool visible)
{
    const int zoneWidth = 48;
    const int zoneTop = 39;
    const int zoneHeight = 201;

    const int zoneX = left ? 0 : 320 - zoneWidth;

    uint16_t color = visible ? COLOR_PANEL : COLOR_BACKGROUND;

    // Aanraakstrook inkleuren
    tft.fillRect(zoneX, zoneTop, zoneWidth, zoneHeight, color);

    // Chevron opnieuw tekenen
    if (left)
    {
        tft.drawLine(29, 116, 23, 122, COLOR_MUTED);
        tft.drawLine(23, 122, 29, 128, COLOR_MUTED);
    }
    else
    {
        tft.drawLine(291, 116, 297, 122, COLOR_MUTED);
        tft.drawLine(297, 122, 291, 128, COLOR_MUTED);
    }
}

void Display::showWandelgekkiesScreen()
{
    showWandelgekkies(tft);
}