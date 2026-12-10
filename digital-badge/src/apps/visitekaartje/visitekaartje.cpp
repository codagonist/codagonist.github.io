#include "visitekaartje.h"
#include "config.h"
#include "fonts/fonts.h"

extern "C" const lv_img_dsc_t visitekaartje_avatar, visitekaartje_hello, visitekaartje_thumb;   // tools/make_avatar.py

// ---- what the card says (change here) ---------------------------------------
static const char *NAME     = "Jeff";
static const char *ROLE     = "Frontend Developer";
static const char *LOCATION = "Rotterdam, NL";
static const char *QR_URL   = "https://www.instagram.com/jeffklunder/";
static const char *QR_LABEL = "@jeffklunder";
static const char *GREETING = "Hi there! :-)";

// Page 3 animation (ms since the page was shown)
static const int32_t TYPE_AT    = 400;     // the greeting starts to appear
static const int32_t TYPE_STEP  = 70;      // one more character every this long
static const int32_t THUMB_AT   = 2000;    // the thumb fades in
static const int32_t THUMB_FADE = 350;

// Black background (an LCD shows black with the backlight only), cyan accents.
#define C_BG    lv_color_hex(0x000000)
#define C_CYAN  lv_color_hex(0x22D3EE)
#define C_LIGHT lv_color_hex(0xBDF3FF)
#define C_DIM   lv_color_hex(0x0E7490)

// Page 1 and 3 blink: skin-coloured eyelids drop over the eyes (all values in ms or screen pixels)
static const int32_t BLINK_MIN   = 2500;   // random pause between two blinks
static const int32_t BLINK_MAX   = 5500;
static const int32_t BLINK_CLOSE = 70;
static const int32_t BLINK_HOLD  = 60;
static const int32_t BLINK_OPEN  = 90;
static const int LID_W = 24, LID_H = 12;                      // eye patch size in screen pixels; its position differs per page
#define C_LID   lv_color_hex(0xE99A80)                         // skin around the eyes; tune by eye on the device
#define C_LASH  lv_color_hex(0x623439)

static const int PAGES = 3;
static lv_obj_t *pages[PAGES];
static int current;

// ---- helpers ----------------------------------------------------------------

// Everything on the card is decoration: taps must reach the screen, not a child object.
static lv_obj_t *plain(lv_obj_t *o)
{
    lv_obj_clear_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color, int cy)
{
    lv_obj_t *l = plain(lv_label_create(parent));
    lv_label_set_text(l, text);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, cy - lv_font_get_line_height(font) / 2);   // cy = vertical centre in pixels
    return l;
}

// Box with optional outline (borderW > 0 = outline only). Square corners: pixel look.
static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t color, int borderW = 0)
{
    lv_obj_t *o = plain(lv_obj_create(parent));
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    if (borderW) {
        lv_obj_set_style_border_width(o, borderW, 0);
        lv_obj_set_style_border_color(o, color, 0);
    } else {
        lv_obj_set_style_bg_color(o, color, 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    }
    return o;
}

static lv_obj_t *avatar(lv_obj_t *parent)
{
    lv_obj_t *a = plain(lv_img_create(parent));
    lv_img_set_src(a, &visitekaartje_avatar);
    lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 87);            // 200 x 200, centre at y = 187
    return a;
}

struct Blink {
    lv_obj_t *lid[2];     // left and right eyelid
    int32_t start;        // when the current pause began
    int32_t wait;         // how long this pause lasts
    int h;                // current eyelid height
};
static Blink blinks[2];   // [0] = page 1, [1] = page 3

static void animateBlink(void *page, int32_t)
{
    Blink &b = *(Blink *)lv_obj_get_user_data((lv_obj_t *)page);
    int32_t dt = lv_tick_elaps(b.start) - b.wait;             // time since the blink began (negative while waiting)
    int h = 0;
    if (dt >= 0) {
        if (dt < BLINK_CLOSE) h = LID_H * dt / BLINK_CLOSE;
        else if (dt < BLINK_CLOSE + BLINK_HOLD) h = LID_H;
        else if (dt < BLINK_CLOSE + BLINK_HOLD + BLINK_OPEN) h = LID_H * (BLINK_CLOSE + BLINK_HOLD + BLINK_OPEN - dt) / BLINK_OPEN;
        else {
            b.start = lv_tick_get();
            b.wait = lv_rand(BLINK_MIN, BLINK_MAX);
        }
    }
    h &= ~1;                                                  // even heights: the avatar's pixels are 2x2
    if (h == b.h) return;                                     // only touch the objects when it changes
    b.h = h;
    for (lv_obj_t *l : b.lid) {
        if (h) { lv_obj_set_height(l, h); lv_obj_clear_flag(l, LV_OBJ_FLAG_HIDDEN); }
        else lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN);
    }
}

// Eyelids for the avatar on page p. x0/x1 = left/right eye patch, y = top of both, in page pixels.
// Create them after the avatar image(s) so they are drawn on top.
static void eyelids(lv_obj_t *p, Blink &b, int x0, int x1, int y)
{
    int x[2] = {x0, x1};
    for (int i = 0; i < 2; i++) {
        b.lid[i] = box(p, x[i], y, LID_W, 2, C_LID);
        lv_obj_set_style_border_side(b.lid[i], LV_BORDER_SIDE_BOTTOM, 0);   // lash line along the lower edge
        lv_obj_set_style_border_width(b.lid[i], 2, 0);
        lv_obj_set_style_border_color(b.lid[i], C_LASH, 0);
        lv_obj_add_flag(b.lid[i], LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_user_data(p, &b);
}

static lv_obj_t *newPage(lv_obj_t *scr)
{
    lv_obj_t *p = plain(lv_obj_create(scr));
    lv_obj_remove_style_all(p);
    lv_obj_set_size(p, SCREEN_W, SCREEN_H);
    return p;
}

// ---- the three pages ----------------------------------------------------------

static void pageIntro(lv_obj_t *p)
{
    label(p, NAME, &pixel_28, C_CYAN, 28);
    box(p, 20, 50, 200, 2, C_CYAN);
    label(p, ROLE, &pixel_20, C_LIGHT, 70);
    avatar(p);
    eyelids(p, blinks[0], 90, 138, 165);                  // avatar sits at x 20, y 87
    label(p, LOCATION, &pixel_16, C_CYAN, 306);
}

static void pageConnect(lv_obj_t *p)
{
    label(p, "Let's connect!", &pixel_28, C_CYAN, 28);
    box(p, 20, 50, 200, 2, C_CYAN);

    box(p, 26, 62, 188, 188, lv_color_white());           // light panel: the QR needs a light margin around it
    lv_obj_t *qr = plain(lv_qrcode_create(p, 174, lv_color_hex(0x001018), lv_color_white()));
    lv_qrcode_update(qr, QR_URL, strlen(QR_URL));
    lv_obj_align(qr, LV_ALIGN_TOP_MID, 0, 69);

    label(p, QR_LABEL, &pixel_20, C_LIGHT, 272);
    label(p, "Scan the QR code", &pixel_16, C_DIM, 302);
}

static lv_obj_t *greeting, *thumb;
static int32_t helloStart;    // when page 3 was shown
static int helloShown;        // characters of the greeting currently on screen

static void animateHello(void *, int32_t)
{
    int32_t t = lv_tick_elaps(helloStart);

    int n = t < TYPE_AT ? 0 : (t - TYPE_AT) / TYPE_STEP;               // characters visible
    if (n > (int)strlen(GREETING)) n = strlen(GREETING);
    if (n != helloShown) {                                                   // only touch the label when it changes
        char buf[32];
        memcpy(buf, GREETING, n);
        buf[n] = 0;
        lv_label_set_text(greeting, buf);
        helloShown = n;
    }

    int32_t o = t <= THUMB_AT ? 0 : t >= THUMB_AT + THUMB_FADE ? 255 : 255 * (t - THUMB_AT) / THUMB_FADE;
    if (lv_obj_get_style_img_opa(thumb, 0) != o) lv_obj_set_style_img_opa(thumb, o, 0);
}

static void pageHello(lv_obj_t *p)
{
    box(p, 40, 12, 160, 54, C_CYAN, 2);                   // speech bubble with a stepped (pixel) tail
    box(p, 60, 66, 12, 8, C_CYAN);
    box(p, 52, 74, 8, 8, C_CYAN);
    greeting = plain(lv_label_create(p));                 // typed out letter by letter, so it is left-aligned
    lv_label_set_text(greeting, "");
    lv_obj_set_style_text_font(greeting, &pixel_20, 0);
    lv_obj_set_style_text_color(greeting, C_LIGHT, 0);
    lv_obj_set_pos(greeting, 66, 39 - lv_font_get_line_height(&pixel_20) / 2);

    lv_obj_t *hello = plain(lv_img_create(p));            // avatar without thumb; the thumbs-up version fades in on top
    lv_img_set_src(hello, &visitekaartje_hello);
    lv_obj_align(hello, LV_ALIGN_TOP_MID, 0, 80);
    thumb = plain(lv_img_create(p));
    lv_img_set_src(thumb, &visitekaartje_thumb);
    lv_obj_align(thumb, LV_ALIGN_TOP_MID, 0, 80);
    lv_obj_set_style_img_opa(thumb, LV_OPA_TRANSP, 0);
    eyelids(p, blinks[1], 91, 135, 144);                  // images sit at x 35, y 80; the thumb version's eyes are ~2 px lower, the patch covers both

    box(p, 28, 290, 184, 26, C_DIM, 2);
    label(p, "Build \xC2\xB7 Code \xC2\xB7 Share", &pixel_16, C_CYAN, 303);
}

// ---- navigation -----------------------------------------------------------------

static void showPage(int i)
{
    current = (i + PAGES) % PAGES;
    for (int k = 0; k < PAGES; k++) {
        if (k == current) lv_obj_clear_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(pages[k], LV_OBJ_FLAG_HIDDEN);
    }

    for (int k = 0; k < PAGES; k += 2) {                    // pages 1 and 3 blink while they are shown
        lv_anim_del(pages[k], animateBlink);
        if (current != k) continue;
        Blink &bl = blinks[k / 2];
        bl.start = lv_tick_get();
        bl.wait = 1500;                                     // first blink soon after the page appears
        bl.h = 0;
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, pages[k]);                      // deleted together with the page
        lv_anim_set_exec_cb(&a, animateBlink);
        lv_anim_set_values(&a, 0, 1000);                    // value unused; this only calls animateBlink on every frame
        lv_anim_set_time(&a, 1000);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    }

    lv_anim_del(pages[2], animateHello);                    // page 3 plays its animation from the start every time it is shown
    if (current == 2) {
        helloStart = lv_tick_get();
        helloShown = -1;
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, pages[2]);                      // deleted together with the page
        lv_anim_set_exec_cb(&a, animateHello);
        lv_anim_set_values(&a, 0, 1000);                    // value unused; this only calls animateHello on every frame
        lv_anim_set_time(&a, 1000);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    }
}

lv_obj_t *visitekaartjeScreen(lv_event_cb_t onHome)
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, C_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < PAGES; i++) pages[i] = newPage(scr);
    pageIntro(pages[0]);
    pageConnect(pages[1]);
    pageHello(pages[2]);
    showPage(0);

    // SHORT_CLICKED is only sent for a normal tap, so a long press does not also turn the page.
    lv_obj_add_event_cb(scr, [](lv_event_t *) { showPage(current + 1); }, LV_EVENT_SHORT_CLICKED, nullptr);
    // Go home only when the finger is lifted again. Switching screens while it is still down would make the
    // launcher see it as a new press, and the release would then tap the launcher tile and reopen the card.
    static bool leaving;
    leaving = false;
    lv_obj_add_event_cb(scr, [](lv_event_t *) { leaving = true; }, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_add_event_cb(scr, [](lv_event_t *e) {
        if (leaving) ((lv_event_cb_t)lv_event_get_user_data(e))(e);
    }, LV_EVENT_RELEASED, (void *)onHome);
    return scr;
}
