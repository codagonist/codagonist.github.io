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

// Where the breath is, as a share of its length: in until INHALE, held until HOLD, out until EXHALE, then rest.
static const float INHALE = 0.38f, HOLD = 0.46f, EXHALE = 0.86f;

int breathLift(int32_t t, int32_t len, int px)
{
    float p = (float)(((t % len) + len) % len) / len;                       // 0..1 through the breath; a negative t wraps to the end of the last one
    auto ease = [](float x) { return (1.0f - cosf(3.1415927f * x)) / 2.0f; };
    float v = p < INHALE ? ease(p / INHALE)                                  // quick breath in
            : p < HOLD ? 1.0f                                                // short pause at the top
            : p < EXHALE ? 1.0f - ease((p - HOLD) / (EXHALE - HOLD))         // slower breath out
            : 0.0f;                                                          // rest before the next one
    return -(int)lroundf(px * v);
}
