#include <math.h>
#include <string.h>
#include "avatar.h"
#include "avatar_art.h"      // tools/make_avatar_layers.py
#include "core/backlight.h"
#include "core/battery.h"
#include "core/clock.h"
#include "core/pixelui.h"
#include "fonts/fonts.h"

// ---- what the avatar says (change here) -------------------------------------
static const char *const HELLO[]   = {"Hi there! :-)", "Welcome!", "Tap me :-)"};   // taken in turn
static const char *const HAPPY     = "Nice to meet you!";
static const char *const SURPRISED = "Oh! Hello!";
static const char *const ANGRY     = "Stop poking me.";
static const char *const TIRED     = "Long day...";
static const char *const SLEEPING  = "Zzz...";
static const char *const TAGLINE   = "Build \xC2\xB7 Code \xC2\xB7 Share";

// ---- motion (ms and screen pixels; tune by eye on the device) ---------------
static const int32_t BREATH_MIN = 3800, BREATH_MAX = 5000;   // each breath picks its own length
static const int     BODY_PX    = 4;                          // how far the shoulders rise
static const int     HEAD_PX    = 2;                          // how far the head rises
static const int32_t HEAD_LAG   = 150;                        // the head follows the shoulders this much later
static const int     HOP_PX     = 3;                          // happy hop (BODY_PX + HOP_PX <= 8: spare picture rows)
static const int32_t HOP_MS     = 250;
static const int32_t BLINK_MIN  = 2500, BLINK_MAX = 6000;     // pause between blinks
static const int32_t LID_HALF   = 50;                         // half-closed on the way down and up
static const int32_t LID_CLOSED = 100;
static const int32_t DOUBLE_GAP = 150;                        // pause inside a double blink
static const int     DOUBLE_1_IN = 6;                         // about one blink in this many is double
static const int32_t DART_MIN   = 3000, DART_MAX = 7000;      // pause between glances
static const int32_t DART_FOR_MIN = 500, DART_FOR_MAX = 1200; // how long a glance lasts
static const int32_t GLINT_MIN  = 10000, GLINT_MAX = 15000;
static const int32_t GLINT_STEP = 70;                         // per glint frame
static const int     BUBBLE_Y   = 252;                        // top of the bubble; its tail sticks out 10 px above
static const int     FLOAT_PX   = 2;
static const int32_t FLOAT_MS   = 3100;                       // not the breathing period, so they drift apart
static const int32_t TYPE_STEP  = 70;                         // one more character every this long
static const int32_t HELLO_EVERY = 9000;                      // next greeting

// ---- moods ------------------------------------------------------------------
static const int32_t  HAPPY_MS     = 1200;    // after the last face tap: then onDone
static const int32_t  ANGRY_MS     = 2000;
static const int32_t  SURPRISED_MS = 1000;
static const int      ANGRY_TAPS   = 3;
static const int      TIRED_BATTERY = 20;     // below this percentage ...
static const int      NIGHT_FROM = 23, NIGHT_TO = 7;   // ... or between these hours

enum Mood { NEUTRAL, HAPPY_MOOD, SURPRISED_MOOD, ANGRY_MOOD, TIRED_MOOD, SLEEP_MOOD };

static lv_obj_t *body, *head, *face, *eyes, *glint, *bubbleBox, *textLabel;
static lv_obj_t *hearts[2], *zzz[3];
static void (*done)();
static lv_timer_t *doneTimer;

static Mood mood;
static uint32_t breathStart, breathLen;
static uint32_t blinkStart, dartStart, glintStart, textStart, happyStart, angryStart, surprisedStart, tiredChecked;
static int32_t  blinkWait, dartWait, dartFor, glintWait;
static bool     secondBlink, tired, wasDimmed, happy, angry, surprised;
static int      taps, hello, typed;
static const char *text;
static const lv_img_dsc_t *faceShown, *eyesShown, *glintShown, *dartPose;

// Swaps the picture of an overlay; nullptr hides it. Objects are only touched when something changes.
static void show(lv_obj_t *o, const lv_img_dsc_t *&shown, const lv_img_dsc_t *src)
{
    if (src == shown) return;
    shown = src;
    if (src) { lv_img_set_src(o, src); lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN); }
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void visible(lv_obj_t *o, bool on)
{
    if (on == lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) {
        if (on) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
}

static void moveY(lv_obj_t *o, int y)
{
    if (y != lv_obj_get_y_aligned(o)) lv_obj_set_y(o, y);
}

static void say(const char *s)
{
    text = s;
    textStart = lv_tick_get();
    typed = -1;
}

// Smooth 0 -> -px -> 0 over one breath. Screen y grows downwards, so up is negative.
static int lift(int32_t t, int px)
{
    return -(int)lroundf(px * (1.0f - cosf(6.2831853f * t / breathLen)) / 2.0f);
}

static Mood currentMood()
{
    bool dimmed = backlightDimmed();
    if (wasDimmed && !dimmed) { surprised = true; surprisedStart = lv_tick_get(); }
    wasDimmed = dimmed;

    if (surprised && lv_tick_elaps(surprisedStart) >= SURPRISED_MS) surprised = false;
    if (angry && lv_tick_elaps(angryStart) >= ANGRY_MS) angry = false;

    if (lv_tick_elaps(tiredChecked) >= 5000) {
        tiredChecked = lv_tick_get();
        int h, m;
        tired = batteryPercent() < TIRED_BATTERY || (clockNow(h, m) && (h >= NIGHT_FROM || h < NIGHT_TO));
    }

    if (dimmed) return SLEEP_MOOD;
    if (surprised) return SURPRISED_MOOD;
    if (angry) return ANGRY_MOOD;
    if (happy) return HAPPY_MOOD;
    return tired ? TIRED_MOOD : NEUTRAL;
}

static void enter(Mood m)
{
    static const lv_img_dsc_t *const FACES[] = {nullptr, &av_face_happy, &av_face_surprised, &av_face_angry,
                                                &av_face_tired, &av_face_sleep};
    mood = m;
    show(face, faceShown, FACES[m]);
    switch (m) {
        case NEUTRAL:        say(HELLO[hello]); break;
        case HAPPY_MOOD:     say(HAPPY); break;
        case SURPRISED_MOOD: say(SURPRISED); break;
        case ANGRY_MOOD:     say(ANGRY); break;
        case TIRED_MOOD:     say(TIRED); break;
        case SLEEP_MOOD:     say(SLEEPING); break;
    }
}

// Blinks (neutral and tired) and glances (neutral only) share the eye strip; a blink wins.
static void animateEyes()
{
    const lv_img_dsc_t *src = nullptr;

    int32_t dt = (int32_t)lv_tick_elaps(dartStart) - dartWait;       // negative while waiting
    if (dt >= 0) {
        if (!dartPose) {
            dartPose = lv_rand(0, 1) ? &av_eyes_left : &av_eyes_right;
            dartFor = lv_rand(DART_FOR_MIN, DART_FOR_MAX);
        }
        if (dt < dartFor) src = dartPose;
        else {
            dartPose = nullptr;
            dartStart = lv_tick_get();
            dartWait = lv_rand(DART_MIN, DART_MAX);
        }
    }
    if (mood != NEUTRAL) src = nullptr;

    dt = (int32_t)lv_tick_elaps(blinkStart) - blinkWait;
    if (dt >= 0) {
        const lv_img_dsc_t *half = mood == NEUTRAL ? &av_eyes_half : &av_eyes_closed;   // tired eyes are half already
        if (dt < LID_HALF) src = half;
        else if (dt < LID_HALF + LID_CLOSED) src = &av_eyes_closed;
        else if (dt < 2 * LID_HALF + LID_CLOSED) src = half;
        else {
            secondBlink = !secondBlink && lv_rand(1, DOUBLE_1_IN) == 1;   // never three in a row
            blinkStart = lv_tick_get();
            blinkWait = secondBlink ? DOUBLE_GAP : lv_rand(BLINK_MIN, BLINK_MAX);
        }
        if (mood != NEUTRAL && mood != TIRED_MOOD) src = nullptr;
    }
    show(eyes, eyesShown, src);
}

static void animateGlint()
{
    static const lv_img_dsc_t *const FRAMES[] = {&av_glint_0, &av_glint_1, &av_glint_2, &av_glint_3};
    int32_t dt = (int32_t)lv_tick_elaps(glintStart) - glintWait;
    const lv_img_dsc_t *src = nullptr;
    if (dt >= 0) {
        if (dt < 4 * GLINT_STEP) src = FRAMES[dt / GLINT_STEP];
        else {
            glintStart = lv_tick_get();
            glintWait = lv_rand(GLINT_MIN, GLINT_MAX);
        }
    }
    show(glint, glintShown, mood == SLEEP_MOOD ? nullptr : src);
}

static void animateText()
{
    if (mood == NEUTRAL && lv_tick_elaps(textStart) >= HELLO_EVERY) {
        hello = (hello + 1) % (sizeof(HELLO) / sizeof(HELLO[0]));
        say(HELLO[hello]);
    }
    int n = lv_tick_elaps(textStart) / TYPE_STEP;
    if (n > (int)strlen(text)) n = strlen(text);
    if (n == typed) return;
    typed = n;
    char buf[32];
    memcpy(buf, text, n);
    buf[n] = 0;
    lv_label_set_text(textLabel, buf);
}

static void animate(void *, int32_t)
{
    Mood m = currentMood();
    if (m != mood) enter(m);

    uint32_t t = lv_tick_elaps(breathStart);
    if (t >= breathLen) {
        breathStart = lv_tick_get();
        breathLen = lv_rand(BREATH_MIN, BREATH_MAX);
        t = 0;
    }
    int hop = mood == HAPPY_MOOD && lv_tick_elaps(happyStart) < HOP_MS ? -HOP_PX : 0;
    moveY(body, AV_BODY_Y + lift(t, BODY_PX) + hop);
    moveY(head, lift((int32_t)t - HEAD_LAG, HEAD_PX) + hop);
    moveY(bubbleBox, BUBBLE_Y - 10 + (int)lroundf(FLOAT_PX * sinf(6.2831853f * lv_tick_get() / FLOAT_MS)));

    animateEyes();
    animateGlint();
    animateText();

    for (int i = 0; i < 2; i++) {                                   // hearts rise beside the head
        visible(hearts[i], mood == HAPPY_MOOD);
        if (mood == HAPPY_MOOD) moveY(hearts[i], 120 + i * 30 - (int)lv_tick_elaps(happyStart) / 20);
    }
    for (int i = 0; i < 3; i++) {                                   // Zzz drifts up and to the right
        visible(zzz[i], mood == SLEEP_MOOD);
        if (mood != SLEEP_MOOD) continue;
        int age = (lv_tick_get() + i * 500) % 1500;
        lv_obj_set_pos(zzz[i], 188 + age / 60, 80 - age / 25);
    }
}

// Decoration only: taps must reach the screen.
static lv_obj_t *plain(lv_obj_t *o)
{
    lv_obj_clear_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    return o;
}

static lv_obj_t *group(lv_obj_t *parent, int w, int h)
{
    lv_obj_t *o = plain(lv_obj_create(parent));
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    return o;
}

static lv_obj_t *image(lv_obj_t *parent, const lv_img_dsc_t *src, int x, int y)
{
    lv_obj_t *i = plain(lv_img_create(parent));
    lv_img_set_src(i, src);
    lv_obj_set_pos(i, x, y);
    return i;
}

static lv_obj_t *overlay(const lv_img_dsc_t *src, int x, int y)     // hidden until show() / visible()
{
    lv_obj_t *i = image(head, src, x, y);
    lv_obj_add_flag(i, LV_OBJ_FLAG_HIDDEN);
    return i;
}

static void cancelDone()
{
    if (doneTimer) lv_timer_del(doneTimer);
    doneTimer = nullptr;
}

static void onTap(lv_event_t *)
{
    lv_point_t p;
    lv_indev_get_point(lv_indev_get_act(), &p);
    if (p.y >= BUBBLE_Y - 10) { cancelDone(); done(); return; }     // below the face: straight on

    if (angry) return;
    taps = happy ? taps + 1 : 1;
    cancelDone();
    if (taps >= ANGRY_TAPS) {
        happy = false;
        angry = true;
        angryStart = lv_tick_get();
        return;
    }
    happy = true;
    happyStart = lv_tick_get();
    doneTimer = lv_timer_create([](lv_timer_t *) { cancelDone(); done(); }, HAPPY_MS, nullptr);
}

lv_obj_t *avatarScreen(void (*onDone)())
{
    done = onDone;
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // The body picture has spare rows below the screen, so the bottom stays covered while it rises.
    body = image(scr, &av_body, AV_BODY_X, AV_BODY_Y);
    head = group(scr, av_body.header.w, AV_BODY_Y + av_body.header.h);     // head and everything on it moves as one
    image(head, &av_head, AV_HEAD_X, AV_HEAD_Y);
    image(head, &av_chin, AV_CHIN_X, AV_CHIN_Y);
    face = overlay(&av_face_happy, AV_FACE_HAPPY_X, AV_FACE_HAPPY_Y);      // all faces share one position
    eyes = overlay(&av_eyes_closed, AV_EYES_CLOSED_X, AV_EYES_CLOSED_Y);
    glint = overlay(&av_glint_0, AV_GLINT_0_X, AV_GLINT_0_Y);

    for (int i = 0; i < 2; i++) {
        hearts[i] = image(scr, &av_heart, i ? 205 : 14, 120);
        lv_obj_add_flag(hearts[i], LV_OBJ_FLAG_HIDDEN);
    }
    for (lv_obj_t *&z : zzz) {
        z = image(scr, &av_zzz, 188, 80);
        lv_obj_add_flag(z, LV_OBJ_FLAG_HIDDEN);
    }

    bubbleBox = group(scr, 240, 70);                        // 10 px for the tail above a 58 px bubble
    lv_obj_set_y(bubbleBox, BUBBLE_Y - 10);
    pixelBubble(bubbleBox, 20, 10, 200, 58, 110, true);
    textLabel = plain(lv_label_create(bubbleBox));
    lv_label_set_text(textLabel, "");
    lv_obj_set_style_text_font(textLabel, &pixel_20, 0);
    lv_obj_set_style_text_color(textLabel, lv_color_hex(0xBDF3FF), 0);
    lv_obj_set_pos(textLabel, 32, 28 - lv_font_get_line_height(&pixel_20) / 2);
    lv_obj_t *tag = plain(lv_label_create(bubbleBox));
    lv_label_set_text(tag, TAGLINE);
    lv_obj_set_style_text_font(tag, &pixel_16, 0);
    lv_obj_set_style_text_color(tag, lv_color_hex(0x22D3EE), 0);
    lv_obj_set_pos(tag, 32, 52 - lv_font_get_line_height(&pixel_16) / 2);

    faceShown = eyesShown = glintShown = dartPose = nullptr;
    happy = angry = surprised = secondBlink = false;
    wasDimmed = backlightDimmed();
    hello = 0;
    breathStart = blinkStart = dartStart = glintStart = lv_tick_get();
    tiredChecked = lv_tick_get() - 5000;                    // check at once
    breathLen = BREATH_MAX;
    blinkWait = 1500;                                       // first blink and glint soon
    dartWait = DART_MIN;
    glintWait = 2500;
    enter(NEUTRAL);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, body);                              // a child, not the screen: screen loading deletes those
    lv_anim_set_exec_cb(&a, animate);
    lv_anim_set_values(&a, 0, 1000);                        // value unused; this only calls animate on every frame
    lv_anim_set_time(&a, 1000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);

    lv_obj_add_event_cb(scr, onTap, LV_EVENT_CLICKED, nullptr);
    lv_obj_add_event_cb(scr, [](lv_event_t *) { cancelDone(); }, LV_EVENT_DELETE, nullptr);   // e.g. BOOT button
    return scr;
}
