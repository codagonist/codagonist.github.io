#pragma once

// Starts the backlight on PWM at full brightness. Called by displayBegin().
void backlightBegin();

// Dims the backlight after BACKLIGHT_IDLE_MS without a touch and restores it on the next touch. Call from loop().
void backlightUpdate();

// True while the backlight is dimmed (or fading down): the touch that wakes it must not also press a button.
bool backlightDimmed();

// Switches the backlight off for good (power-off): it no longer wakes on touch.
void backlightOff();
