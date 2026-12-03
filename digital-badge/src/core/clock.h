#pragma once

// Starts fetching the time over WiFi in the background (WiFi is switched off again afterwards).
// Networks come from include/secrets.h. Call once from setup().
void clockBegin();

// True once the time is known; fills hour and minute (Dutch local time, summer time included).
bool clockNow(int &hour, int &minute);
