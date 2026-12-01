#include "wandelgekkies.h"
#include "wandelgekkies_logo.h"

void showWandelgekkies(TFT_eSPI& tft)
{
    // Achtergrond: okergeel #fdaf0f
    uint16_t background = tft.color565(253, 175, 15);

    tft.fillScreen(background);

    // Logo centreren op het display
    int x = (tft.width() - WANDELGEKKIES_LOGO_WIDTH) / 2;
    int y = (tft.height() - WANDELGEKKIES_LOGO_HEIGHT) / 2;

    // Witte bitmap tekenen; transparante pixels blijven geel
    tft.drawBitmap(
        x,
        y,
        wandelgekkiesLogoBitmap,
        WANDELGEKKIES_LOGO_WIDTH,
        WANDELGEKKIES_LOGO_HEIGHT,
        TFT_WHITE
    );
}