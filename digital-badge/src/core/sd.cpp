#include "sd.h"
#include <Arduino.h>
#include <SD_MMC.h>
#include "../config.h"

static bool mounted = false;

bool sdBegin()
{
    SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);
    mounted = SD_MMC.begin("/sdcard", true); // true = 1-bit mode (only D0 is wired)
    return mounted;
}
