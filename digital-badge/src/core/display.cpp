#include <Arduino.h>
#include <TFT_eSPI.h>
#include "display.h"

#include "apps/wandelgekkies/wandelgekkies.h"

#define PWR_EN_PIN 10
#define BK_LIGHT_PIN 38

TFT_eSPI tft = TFT_eSPI();

// Kleuren – warm lichtbeige met okergele accenten
#define COLOR_BACKGROUND 0xF79C  // Lichtbeige
#define COLOR_PANEL      0xE6D8  // Iets donkerder beige
#define COLOR_ACCENT     0xD525  // Okergeel
#define COLOR_TEXT       0x2103  // Donkerbruin
#define COLOR_MUTED      0x7BAC  // Warm grijs
#define COLOR_DIVIDER    0xD6B5  // Beige scheidingslijn
#define COLOR_BATTERY    0xD525  // Okergeel

// Navigatiepijlen
void drawArrow(bool left, uint16_t color)
{
    int y = 157;

    if (left)
    {
        tft.fillTriangle(
            20, y,
            32, y - 11,
            32, y + 11,
            color
        );
    }
    else
    {
        tft.fillTriangle(
            220, y,
            208, y - 11,
            208, y + 11,
            color
        );
    }
}

// Batterij
void drawBattery()
{
    tft.drawRoundRect(169, 13, 23, 13, 3, COLOR_TEXT);
    tft.fillRect(192, 17, 3, 5, COLOR_TEXT);
    tft.fillRect(172, 16, 16, 7, COLOR_BATTERY);

    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
    tft.drawString("78%", 224, 20, 2);
}

// Visitekaartje-icoon
void drawBusinessCardIcon()
{
    tft.drawRoundRect(76, 116, 88, 59, 7, COLOR_TEXT);

    // Persoon
    tft.drawCircle(98, 137, 8, COLOR_TEXT);
    tft.drawLine(87, 160, 109, 160, COLOR_TEXT);
    tft.drawLine(87, 160, 91, 150, COLOR_TEXT);
    tft.drawLine(109, 160, 105, 150, COLOR_TEXT);

    // Tekstregels
    tft.drawFastHLine(116, 132, 34, COLOR_TEXT);
    tft.drawFastHLine(116, 143, 34, COLOR_TEXT);
    tft.drawFastHLine(116, 154, 25, COLOR_TEXT);
}

// Wandelgekkies-icoon
void drawFootstepsIcon()
{
    // Linkervoet
    tft.fillEllipse(103, 148, 10, 17, COLOR_TEXT);
    tft.fillCircle(95, 128, 4, COLOR_TEXT);
    tft.fillCircle(102, 124, 4, COLOR_TEXT);
    tft.fillCircle(109, 127, 3, COLOR_TEXT);
    tft.fillCircle(114, 132, 3, COLOR_TEXT);

    // Rechtervoet
    tft.fillEllipse(139, 158, 10, 17, COLOR_TEXT);
    tft.fillCircle(131, 138, 4, COLOR_TEXT);
    tft.fillCircle(138, 134, 4, COLOR_TEXT);
    tft.fillCircle(145, 137, 3, COLOR_TEXT);
    tft.fillCircle(150, 142, 3, COLOR_TEXT);
}

void Display::begin()
{
    pinMode(PWR_EN_PIN, OUTPUT);
    digitalWrite(PWR_EN_PIN, HIGH);

    pinMode(BK_LIGHT_PIN, OUTPUT);

    Serial.begin(115200);

    tft.begin();

    // Portrait: 240 x 320
    tft.setRotation(0);

    digitalWrite(BK_LIGHT_PIN, HIGH);
}

void Display::showHomeScreen(int appIndex)
{
    // Launcher altijd in portretstand
    tft.setRotation(0);

    tft.fillScreen(COLOR_BACKGROUND);

    // Topbar: tijd
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);
    tft.drawString("10:08", 16, 20, 2);

    // Batterijpercentage
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(COLOR_MUTED, COLOR_BACKGROUND);
    tft.drawString("78%", 207, 20, 2);

    // Batterij-icoon
    tft.drawRoundRect(214, 13, 19, 14, 3, COLOR_MUTED);
    tft.fillRect(233, 17, 3, 6, COLOR_MUTED);
    tft.fillRoundRect(217, 16, 12, 8, 2, COLOR_ACCENT);

    // Scheidingslijn
    tft.drawFastHLine(16, 43, 208, COLOR_DIVIDER);

    // Navigatiepijlen
    tft.drawLine(20, 157, 14, 163, COLOR_MUTED);
    tft.drawLine(14, 163, 20, 169, COLOR_MUTED);

    tft.drawLine(220, 157, 226, 163, COLOR_MUTED);
    tft.drawLine(226, 163, 220, 169, COLOR_MUTED);

    // App-icoon
    if (appIndex == 0)
    {
        // Visitekaartje
        tft.drawRoundRect(85, 111, 70, 53, 8, COLOR_ACCENT);

        // Profielafbeelding
        tft.fillCircle(105, 130, 7, COLOR_ACCENT);
        tft.fillRoundRect(96, 140, 18, 12, 6, COLOR_ACCENT);

        // Tekstregels
        tft.drawFastHLine(121, 127, 24, COLOR_TEXT);
        tft.drawFastHLine(121, 136, 24, COLOR_MUTED);
        tft.drawFastHLine(121, 145, 18, COLOR_MUTED);
    }
    else if (appIndex == 1)
    {
        // Wandelgekkies: twee voetafdrukken
        // Linkervoet
        tft.fillEllipse(103, 143, 9, 15, COLOR_ACCENT);

        tft.fillCircle(96, 122, 3, COLOR_ACCENT);
        tft.fillCircle(102, 117, 4, COLOR_ACCENT);
        tft.fillCircle(109, 117, 4, COLOR_ACCENT);
        tft.fillCircle(115, 121, 3, COLOR_ACCENT);
        tft.fillCircle(119, 127, 2, COLOR_ACCENT);

        // Rechtervoet
        tft.fillEllipse(139, 151, 9, 15, COLOR_ACCENT);

        tft.fillCircle(132, 130, 3, COLOR_ACCENT);
        tft.fillCircle(138, 125, 4, COLOR_ACCENT);
        tft.fillCircle(145, 125, 4, COLOR_ACCENT);
        tft.fillCircle(151, 129, 3, COLOR_ACCENT);
        tft.fillCircle(155, 135, 2, COLOR_ACCENT);
    }

    // Applicatienaam: bewust kleiner zodat deze op één regel past
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(COLOR_TEXT, COLOR_BACKGROUND);

    if (appIndex == 0)
    {
        tft.drawString("Visitekaartje", 120, 205, 2);
    }
    else
    {
        tft.drawString("Wandelgekkies", 120, 205, 2);
    }

    // Subtekst
    tft.setTextColor(COLOR_MUTED, COLOR_BACKGROUND);
    tft.drawString("tik om te openen", 120, 230, 2);

    // Pagina-indicator
    tft.fillCircle(112, 282, appIndex == 0 ? 4 : 3, appIndex == 0 ? COLOR_ACCENT : COLOR_MUTED);
    tft.fillCircle(128, 282, appIndex == 1 ? 4 : 3, appIndex == 1 ? COLOR_ACCENT : COLOR_MUTED);
}

void Display::showTouchFeedback(bool left, bool visible)
{
    drawArrow(
        left,
        visible ? COLOR_ACCENT : COLOR_TEXT
    );
}

void Display::showWandelgekkiesScreen()
{
    // Wandelgekkies gebruikt de oorspronkelijke landschapsstand
    tft.setRotation(1);

    showWandelgekkies(tft);
}
