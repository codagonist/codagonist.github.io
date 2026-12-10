#include "gallery.h"
#include <string.h>
#include <strings.h>
#include "config.h"

static const char *DIR_PATH = "S:/photos";
static const int MAX_PHOTOS = 64;
static const int NAME_LEN = 128;
static const uint32_t MAX_PIXELS = 1200000;   // decoded in RAM (PSRAM): bigger than this would run out of memory

static char names[MAX_PHOTOS][NAME_LEN];
static int count, current;
static char rejected[NAME_LEN];                  // first file that was skipped, shown when nothing matches
static lv_obj_t *img, *msg;

static bool isPhoto(const char *n)
{
    if (n[0] == '.' || n[0] == '/') return false;            // macOS "._x.jpg" junk files, sub-folders
    const char *ext = strrchr(n, '.');
    return ext && (!strcasecmp(ext, ".jpg") || !strcasecmp(ext, ".jpeg") || !strcasecmp(ext, ".png"));
}

static void scan()
{
    count = 0;
    rejected[0] = 0;
    lv_fs_dir_t dir;
    if (lv_fs_dir_open(&dir, DIR_PATH) != LV_FS_RES_OK) return;
    char n[300];                                             // LVGL copies the name in unchecked; FAT names can reach 255
    while (count < MAX_PHOTOS && lv_fs_dir_read(&dir, n) == LV_FS_RES_OK && n[0]) {
        if (isPhoto(n) && strlen(n) < NAME_LEN) strcpy(names[count++], n);
        else if (!rejected[0] && n[0] != '.') snprintf(rejected, sizeof rejected, "%s", n);   // wrong extension or name too long
    }
    lv_fs_dir_close(&dir);
}

static void say(const char *text)
{
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(msg, text);
    lv_obj_clear_flag(msg, LV_OBJ_FLAG_HIDDEN);
}

static void show(int i)
{
    if (!count) {
        static char none[NAME_LEN + 64];
        snprintf(none, sizeof none, "Geen foto's in /photos\n%s%s", rejected[0] ? "overgeslagen:\n" : "", rejected);
        say(none);
        return;
    }
    current = (i + count) % count;

    static char path[16 + NAME_LEN];
    snprintf(path, sizeof path, "%s/%s", DIR_PATH, names[current]);
    lv_img_header_t h;
    if (lv_img_decoder_get_info(path, &h) != LV_RES_OK) {
        static char err[NAME_LEN + 24];
        snprintf(err, sizeof err, "Kan niet lezen:\n%s", names[current]);
        say(err);
        return;
    }
    if ((uint32_t)h.w * h.h > MAX_PIXELS) {
        static char big[NAME_LEN + 40];
        snprintf(big, sizeof big, "Te groot (%dx%d):\n%s\nverklein op je Mac", h.w, h.h, names[current]);
        say(big);
        return;
    }
    lv_obj_add_flag(msg, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(img, LV_OBJ_FLAG_HIDDEN);
    lv_img_set_src(img, path);
    // Fit bigger photos on the screen. Zoom is 256 = 100%; the object keeps its size, so just centre it.
    int zoom = 256;
    if (h.w > SCREEN_W || h.h > SCREEN_H) zoom = LV_MIN(SCREEN_W * 256 / h.w, SCREEN_H * 256 / h.h);
    lv_img_set_zoom(img, zoom);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
}

lv_obj_t *galleryScreen(lv_event_cb_t onHome)
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    img = lv_img_create(scr);
    lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE);           // taps must reach the screen
    msg = lv_label_create(scr);
    lv_obj_set_width(msg, SCREEN_W - 20);
    lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(msg, lv_color_white(), 0);
    lv_obj_align(msg, LV_ALIGN_CENTER, 0, 0);

    scan();
    show(0);

    // Same gestures as Visitekaartje: tap = next, long press = home on release (see there for why).
    lv_obj_add_event_cb(scr, [](lv_event_t *) { show(current + 1); }, LV_EVENT_SHORT_CLICKED, nullptr);
    static bool leaving;
    leaving = false;
    lv_obj_add_event_cb(scr, [](lv_event_t *) { leaving = true; }, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_add_event_cb(scr, [](lv_event_t *e) {
        if (leaving) ((lv_event_cb_t)lv_event_get_user_data(e))(e);
    }, LV_EVENT_RELEASED, (void *)onHome);
    return scr;
}
