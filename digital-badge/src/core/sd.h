#pragma once

// Mounts the microSD card at /sdcard (LVGL drive letter 'S'). Call after displayBegin() (that powers pin 10).
// Returns false when no card / bad format: apps must keep working without it.
bool sdBegin();
