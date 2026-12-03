#pragma once
#include <lvgl.h>

// Starts the TFT + LVGL. Call once from setup().
void displayBegin();

// Landscape is 320x240, portrait 240x320. LVGL rotates the whole screen.
void displaySetLandscape(bool landscape);

// Call from loop().
void displayUpdate();
