#pragma once

// Hold the ON/OFF button (GPIO 21) for POWER_OFF_HOLD_MS to switch the badge off. Call from loop().
// The hardware switch only powers the board on: switching off has to be done by firmware (LilyGo power_on example).
// On battery the board dies; on USB-C it stays powered, so the screen just goes dark until RST is pressed.
void powerUpdate();
