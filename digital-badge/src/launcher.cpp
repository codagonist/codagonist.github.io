#include <lvgl.h>
#include "launcher.h"
#include "config.h"
#include "core/display.h"
#include "core/touch.h"
#include "apps/wandelgekkies/wandelgekkies.h"

// Warm beige with ochre accents (same palette as before, as RGB888)
#define C_BG      lv_color_hex(0xF7F3E6)
#define C_ACCENT  lv_color_hex(0xD6A629)
#define C_TEXT    lv_color_hex(0x212018)
#define C_MUTED   lv_color_hex(0x7B7563)
#define C_DIVIDER lv_color_hex(0xD6D6AD)

static const int APP_COUNT = 2;
static const char *APP_NAMES[APP_COUNT] = {"Visitekaartje", "Wandelgekkies"};
static int currentApp = 0;

static void setOrientation(bool landscape)
{
    displaySetLandscape(landscape);
    touchSetLandscape(landscape);
}

static void onWandelgekkiesTap(lv_event_t *)
{
    setOrientation(false);
    launcherShow();                       // rebuilds the launcher; old screen is deleted by lv_scr_load_anim
}

static void openApp(lv_event_t *e)
{
    if ((int)(intptr_t)lv_event_get_user_data(e) != 1) return;   // Visitekaartje: not built yet
    setOrientation(true);
    lv_scr_load_anim(wandelgekkiesScreen(onWandelgekkiesTap), LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

static lv_obj_t *plain(lv_obj_t *parent, int w, int h, int radius, lv_color_t fill, int borderW = 0)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_radius(o, radius, 0);
    if (borderW) {
        lv_obj_set_style_border_width(o, borderW, 0);
        lv_obj_set_style_border_color(o, fill, 0);
    } else {
        lv_obj_set_style_bg_color(o, fill, 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    }
    return o;
}

static void buildTile(lv_obj_t *tile, int i)
{
    lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tile, openApp, LV_EVENT_CLICKED, (void *)(intptr_t)i);

    if (i == 0) {                                                   // business card icon
        lv_obj_t *card = plain(tile, 70, 53, 8, C_ACCENT, 2);
        lv_obj_align(card, LV_ALIGN_CENTER, 0, -30);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_t *head = plain(card, 14, 14, LV_RADIUS_CIRCLE, C_ACCENT);
        lv_obj_align(head, LV_ALIGN_LEFT_MID, 12, -4);
        lv_obj_t *l1 = plain(card, 24, 2, 0, C_TEXT);
        lv_obj_align(l1, LV_ALIGN_RIGHT_MID, -10, -8);
        lv_obj_t *l2 = plain(card, 24, 2, 0, C_MUTED);
        lv_obj_align(l2, LV_ALIGN_RIGHT_MID, -10, 2);
    } else {                                                        // half-size logo
        lv_obj_t *img = lv_img_create(tile);
        lv_img_set_src(img, &wandelgekkies_logo);
        lv_img_set_zoom(img, 128);
        lv_obj_set_style_img_recolor(img, C_ACCENT, 0);
        lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
        lv_obj_align(img, LV_ALIGN_CENTER, 0, -30);
    }
    lv_obj_align(label(tile, APP_NAMES[i], &lv_font_montserrat_16, C_TEXT), LV_ALIGN_CENTER, 0, 45);
    lv_obj_align(label(tile, "tik om te openen", &lv_font_montserrat_14, C_MUTED), LV_ALIGN_CENTER, 0, 70);
}

static void onArrow(lv_event_t *e)
{
    currentApp = (currentApp + (int)(intptr_t)lv_event_get_user_data(e) + APP_COUNT) % APP_COUNT;
    launcherShow();
}

static void arrow(lv_obj_t *scr, const char *symbol, lv_align_t align, int dir)
{
    lv_obj_t *a = label(scr, symbol, &lv_font_montserrat_16, C_MUTED);
    lv_obj_align(a, align, align == LV_ALIGN_LEFT_MID ? 6 : -6, 0);
    lv_obj_add_flag(a, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(a, 20);
    lv_obj_add_event_cb(a, onArrow, LV_EVENT_CLICKED, (void *)(intptr_t)dir);
}

void launcherShow()
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Top bar (static for now)
    lv_obj_align(label(scr, "10:08", &lv_font_montserrat_14, C_TEXT), LV_ALIGN_TOP_LEFT, 16, 12);
    lv_obj_align(label(scr, "78%", &lv_font_montserrat_14, C_MUTED), LV_ALIGN_TOP_RIGHT, -16, 12);
    lv_obj_t *line = plain(scr, 208, 1, 0, C_DIVIDER);
    lv_obj_align(line, LV_ALIGN_TOP_MID, 0, 43);

    // Current app: tap to open
    lv_obj_t *tile = lv_obj_create(scr);
    lv_obj_remove_style_all(tile);
    lv_obj_set_size(tile, SCREEN_W - 80, SCREEN_H - 44);
    lv_obj_align(tile, LV_ALIGN_TOP_MID, 0, 44);
    buildTile(tile, currentApp);

    arrow(scr, LV_SYMBOL_LEFT, LV_ALIGN_LEFT_MID, -1);
    arrow(scr, LV_SYMBOL_RIGHT, LV_ALIGN_RIGHT_MID, 1);

    // Page dots
    for (int i = 0; i < APP_COUNT; i++) {
        lv_obj_t *dot = plain(scr, 8, 8, LV_RADIUS_CIRCLE, i == currentApp ? C_ACCENT : C_MUTED);
        lv_obj_align(dot, LV_ALIGN_BOTTOM_MID, (i - (APP_COUNT - 1) / 2.0f) * 16, -34);
    }

    lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}
