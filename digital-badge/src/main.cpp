
#include <Arduino.h>
#include <TFT_eSPI.h>

// Aansluitingen van de LilyGO T-HMI
#define PWR_EN_PIN 10
#define BK_LIGHT_PIN 38

TFT_eSPI tft = TFT_eSPI();

void setup()
{
    // Schermvoeding inschakelen
    pinMode(PWR_EN_PIN, OUTPUT);
    digitalWrite(PWR_EN_PIN, HIGH);

    // Achtergrondverlichting inschakelen
    pinMode(BK_LIGHT_PIN, OUTPUT);

    Serial.begin(115200);

    // Display initialiseren
    tft.begin();
    tft.setRotation(0);

    digitalWrite(BK_LIGHT_PIN, HIGH);

    // Eerste testweergave
    tft.fillScreen(TFT_BLACK);
    tft.setTextDatum(MC_DATUM);

    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString("DIGITAL BADGE", 120, 120, 4);

    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Hello, Jeff!", 120, 170, 2);
}

void loop()
{
    // Voor deze test gebeurt er verder niets.
}
