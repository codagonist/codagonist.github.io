#pragma once

// Battery level 0..100 from the cell voltage (no fuel gauge on the board, so this is an estimate).
// While USB is charging the voltage reads high, so expect ~100 then.
int batteryPercent();

// True while USB-C charges (inferred from the voltage, see battery.cpp).
bool batteryCharging();
