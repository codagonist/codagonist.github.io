#include <lvgl.h>
#include "launcher.h"
#include "config.h"
#include "fonts/fonts.h"
#include "core/display.h"
#include "core/touch.h"
#include "core/battery.h"
#include "core/clock.h"
#include "apps/avatar/avatar.h"
#include "apps/visitekaartje/visitekaartje.h"
#include "apps/wandelgekkies/wandelgekkies.h"
#include "apps/gallery/gallery.h"

// Warm beige palette. Background picked by eye on the device (swatch C of a 12-colour test): the panel
// renders cooler/bluer than the values suggest, so don't judge these hex values on a monitor or photo.
#define C_BG    lv_color_hex(0xA39878)
#define C_INK   lv_color_hex(0x2E2A1C)
#define C_MUTED lv_color_hex(0x6C634C)
#define C_LINE  lv_color_hex(0x847B60)

struct App {
    const char *name;
    const lv_img_dsc_t *icon;
    void (*open)();              // nullptr = not built yet
};

static void openVisitekaartje();
static void openWandelgekkies();
static void openGallery();
static const App APPS[] = {
    {"visitekaartje", &visitekaartje_icon, openVisitekaartje},
    {"wandelgekkies", &wandelgekkies_icon, openWandelgekkies},
    {"gallery", &gallery_icon, openGallery},
};
static const int APP_COUNT = sizeof(APPS) / sizeof(APPS[0]);
static int currentApp = 0;

// ---- helpers -------------------------------------------------------------

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

// Plain box without any default styling. borderW > 0 draws an outline instead of a fill.
static lv_obj_t *box(lv_obj_t *parent, int w, int h, int radius, lv_color_t color, int borderW = 0)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_radius(o, radius, 0);
    if (borderW) {
        lv_obj_set_style_border_width(o, borderW, 0);
        lv_obj_set_style_border_color(o, color, 0);
    } else {
        lv_obj_set_style_bg_color(o, color, 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    }
    return o;
}

// Positions are given as the centre of the object in screen pixels (portrait 240x320).
static void centerAt(lv_obj_t *o, int x, int y)
{
    lv_obj_align(o, LV_ALIGN_CENTER, x - SCREEN_W / 2, y - SCREEN_H / 2);
}

// ---- navigation ----------------------------------------------------------

static void setOrientation(bool landscape)
{
    displaySetLandscape(landscape);
    touchSetLandscape(landscape);
}

void launcherHome()
{
    setOrientation(false);
    launcherShow();                      // rebuilds the home screen; old screen is deleted by lv_scr_load_anim
}

static void onWandelgekkiesTap(lv_event_t *)
{
    launcherHome();
}

static void onVisitekaartjeHome(lv_event_t *)
{
    launcherShow();                      // long press on the card: back to the home screen
}

void launcherShowAvatar()
{
    lv_scr_load_anim(avatarScreen(launcherShow), LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}

static void openVisitekaartje()
{
    lv_scr_load_anim(visitekaartjeScreen(onVisitekaartjeHome), LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}

static void openGallery()
{
    lv_scr_load_anim(galleryScreen(onVisitekaartjeHome), LV_SCR_LOAD_ANIM_NONE, 0, 0, true);   // long press = home, same as the card
}

static void openWandelgekkies()
{
    setOrientation(true);
    lv_scr_load_anim(wandelgekkiesScreen(onWandelgekkiesTap), LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
}

static void onTile(lv_event_t *)
{
    if (APPS[currentApp].open) APPS[currentApp].open();
}

static void onArrow(lv_event_t *e)
{
    currentApp = (currentApp + (int)(intptr_t)lv_event_get_user_data(e) + APP_COUNT) % APP_COUNT;
    launcherShow();
}

// ---- screen parts --------------------------------------------------------

static lv_obj_t *clockLabel;
static lv_obj_t *homeScreen;              // the home screen while it exists

static void updateClock()
{
    if (!lv_obj_is_valid(clockLabel)) return;                                // screen was replaced (e.g. app open)
    int h, m;
    if (clockNow(h, m)) lv_label_set_text_fmt(clockLabel, "%02d:%02d", h, m);
    else lv_label_set_text(clockLabel, "--:--");                             // time not known yet
}

static lv_obj_t *battLabel, *battFill;

static void updateBattery()
{
    if (!lv_obj_is_valid(battLabel) || !lv_obj_is_valid(battFill)) return;   // screen was replaced (e.g. app open)
    int pct = batteryPercent();
    lv_label_set_text_fmt(battLabel, "%d%%", pct);
    lv_obj_set_width(battFill, 1 + 9 * pct / 100);                           // inner width of the icon: 1..10 px
}

static void battery(lv_obj_t *scr)
{
    battLabel = label(scr, "", &lv_font_montserrat_14, C_INK);
    lv_obj_set_width(battLabel, 40);                                         // fixed box, right-aligned: no jitter when digits change
    lv_obj_set_style_text_align(battLabel, LV_TEXT_ALIGN_RIGHT, 0);
    centerAt(battLabel, 186, 12);
    centerAt(box(scr, 18, 12, 1, C_INK, 1), 227, 12);                        // body outline
    centerAt(box(scr, 2, 6, 0, C_INK), 237, 12);                             // nub
    battFill = box(scr, 10, 8, 0, C_INK);
    lv_obj_align(battFill, LV_ALIGN_TOP_LEFT, 222, 8);                       // fill grows to the right
    updateBattery();
    static lv_timer_t *timer = lv_timer_create([](lv_timer_t *) { updateBattery(); }, 10000, nullptr);
    (void)timer;
}

// Chevron pointing left (dir -1) or right (dir 1); the tap area is larger than the drawing.
static void arrow(lv_obj_t *scr, int dir)
{
    static lv_point_t left[] = {{8, 0}, {0, 12}, {8, 24}};
    static lv_point_t right[] = {{0, 0}, {8, 12}, {0, 24}};
    lv_obj_t *a = lv_line_create(scr);
    lv_line_set_points(a, dir < 0 ? left : right, 3);
    lv_obj_set_style_line_width(a, 3, 0);
    lv_obj_set_style_line_color(a, C_MUTED, 0);
    lv_obj_set_style_line_rounded(a, true, 0);
    centerAt(a, dir < 0 ? 18 : SCREEN_W - 18, 164);
    lv_obj_add_flag(a, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(a, 24);
    lv_obj_add_event_cb(a, onArrow, LV_EVENT_CLICKED, (void *)(intptr_t)dir);
}

void launcherShow()
{
    const App &app = APPS[currentApp];

    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    battery(scr);
    clockLabel = label(scr, "", &clock_font, C_INK);
    centerAt(clockLabel, SCREEN_W / 2, 76);
    updateClock();
    static lv_timer_t *clockTimer = lv_timer_create([](lv_timer_t *) { updateClock(); }, 1000, nullptr);
    (void)clockTimer;
    centerAt(box(scr, 208, 1, 0, C_LINE), SCREEN_W / 2, 112);

    // Current app: tap icon, name or hint to open it
    lv_obj_t *tile = box(scr, SCREEN_W - 80, 170, 0, C_BG);
    lv_obj_set_style_bg_opa(tile, LV_OPA_TRANSP, 0);
    centerAt(tile, SCREEN_W / 2, 205);
    lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(tile, onTile, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *icon = lv_img_create(tile);
    lv_img_set_src(icon, app.icon);
    lv_obj_set_style_img_recolor(icon, C_INK, 0);                           // icon is an alpha mask: drawn in this colour
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, 170 - 205);
    lv_obj_align(label(tile, app.name, &lv_font_montserrat_16, C_INK), LV_ALIGN_CENTER, 0, 246 - 205);
    lv_obj_align(label(tile, "tik om te openen", &lv_font_montserrat_12, C_MUTED), LV_ALIGN_CENTER, 0, 271 - 205);

    arrow(scr, -1);
    arrow(scr, 1);

    for (int i = 0; i < APP_COUNT; i++)                                     // page dots
        centerAt(box(scr, 8, 8, LV_RADIUS_CIRCLE, i == currentApp ? C_INK : C_MUTED),
                 SCREEN_W / 2 + (i - (APP_COUNT - 1) / 2.0f) * 16, 300);

    lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_NONE, 0, 0, true);
    homeScreen = scr;
    lv_obj_add_event_cb(scr, [](lv_event_t *e) {
        if (lv_event_get_target(e) == homeScreen) homeScreen = nullptr;    // an app may get the same address later
    }, LV_EVENT_DELETE, nullptr);
}

void launcherUpdate()
{
    // only the home screen: an open app (QR code, photos) is never taken away
    if (homeScreen && lv_scr_act() == homeScreen && lv_disp_get_inactive_time(nullptr) > AVATAR_IDLE_MS)
        launcherShowAvatar();
}
