#include <Arduino.h>
#include "core/display.h"

Display display;

void setup()
{
    display.begin();
    display.showStartupScreen();
}

void loop()
{
}
