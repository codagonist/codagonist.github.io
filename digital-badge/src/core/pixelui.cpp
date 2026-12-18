#include <math.h>
#include "pixelui.h"

static void box(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t color)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
}

// Built from plain boxes, so it stays crisp. The line on the tail's side has a gap that the tail's outline continues.
void pixelBubble(lv_obj_t *p, int x, int y, int w, int h, int tx, bool tailUp)
{
    const lv_color_t line = lv_color_hex(0x22D3EE), fill = lv_color_black();
    const int tw = 20, dir = tailUp ? -1 : 1;
    const int near = tailUp ? y : y + h - 2, far = tailUp ? y + h - 2 : y;   // the lines with and without the tail

    box(p, x + 2, y + 2, w - 4, h - 4, fill);
    box(p, x + 4, far, w - 8, 2, line);
    box(p, x + 4, near, tx - (x + 4), 2, line);                        // left of the tail
    box(p, tx + tw, near, x + w - 4 - (tx + tw), 2, line);             // right of the tail
    box(p, x, y + 4, 2, h - 8, line);
    box(p, x + w - 2, y + 4, 2, h - 8, line);
    box(p, x + 2, y + 2, 2, 2, line);                                  // corner steps
    box(p, x + w - 4, y + 2, 2, 2, line);
    box(p, x + 2, y + h - 4, 2, 2, line);
    box(p, x + w - 4, y + h - 4, 2, 2, line);
    for (int i = 0; i < 5; i++) {                                      // tail: both sides step inwards to a point
        if (i < 4) box(p, tx + 2 * i + 2, near + dir * 2 * i, tw - 4 - 4 * i, 2, fill);
        box(p, tx + 2 * i, near + dir * 2 * i, 2, 2, line);
        box(p, tx + tw - 2 - 2 * i, near + dir * 2 * i, 2, 2, line);
    }
}

int breathLift(int32_t t, int32_t len, int px)
{
    return -(int)lroundf(px * (1.0f - cosf(6.2831853f * t / len)) / 2.0f);
}
