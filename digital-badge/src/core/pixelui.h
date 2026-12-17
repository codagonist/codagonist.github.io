#pragma once
#include <lvgl.h>

// Pixel-art speech bubble (cyan 2 px outline, black inside, corners cut in steps). The tail is 20 px wide, 10 px long,
// starts at x = tx and points down, or up with tailUp.
void pixelBubble(lv_obj_t *parent, int x, int y, int w, int h, int tx, bool tailUp = false);
