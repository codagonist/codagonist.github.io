#include "wandelgekkies.h"
#include "wandelgekkies_logo_layers.h"

// One master animation is called on every frame; it reads the clock T (ms since the screen opened) and sets the
// opacity of every piece from it.
// First an intro plays once, then feet, dots and rays keep repeating. Tweak the timing below (all in milliseconds).
static const int32_t INTRO_MS     = 2200;   // the walking starts when the intro ends
static const int32_t TEXT_AT[3]   = {300, 700, 1400};   // lettering appears in 3 steps: "de", "Wandelgekkies", "Rotterdam"
static const int32_t TEXT_FADE    = 500;
static const int32_t RAY_IN_AT    = 1000;   // rays appear one by one, left to right
static const int32_t RAY_IN_STEP  = 150;
static const int32_t RAY_IN_FADE  = 400;

// The dotted line stays visible (dim) and a bright "light" runs along it, again and again.
static const int32_t DASH_IN_AT   = 1600;   // intro: dashes fade in one after another
static const int32_t DASH_IN_STEP = 60;
static const int32_t DASH_IN_FADE = 300;
static const int32_t DASH_CYCLE   = 3000;   // time for the light to run along the whole line (loops seamlessly)
static const int32_t DASH_TAIL    = 5;      // how many dashes the light's glow trails behind it
static const int32_t DASH_MIN     = 110;    // dimmest a dash gets (0..255)

// Feet walk: left, right, left, ... forever.
static const int32_t STEP_CYCLE    = 3000;  // time for one left + one right step
static const int32_t STEP_OFFSET   = 1500;  // right foot starts this long after the left
static const int32_t STEP_SHOW     = 1900;  // how long a footprint stays before it has faded out completely
static const int32_t STEP_FADE_IN  = 400;   // sole fade-in
static const int32_t STEP_FADE_OUT = 600;   // footprint fade-out (at the end of STEP_SHOW)
static const int32_t TOE_START     = 250;   // first toe appears this long after the sole starts
static const int32_t TOE_DELAY     = 120;   // next toes follow one after another
static const int32_t TOE_FADE      = 300;
static const int32_t TOE_POP       = 4;     // toes slide up this many pixels while fading in (0 = off)
static const int32_t RAY_PERIOD = 3000;    // one breath of a sun ray
static const int32_t RAY_PHASE  = 600;     // offset between rays (period / 5 = an even wave across all 5)
static const int32_t RAY_MIN    = 30;      // dimmest a ray gets (0..255); lower = more visible breathing

static const int N_RAYS = 5, N_DASHES = 15, N_FOOT = 6;
static lv_obj_t *rays[N_RAYS], *dashes[N_DASHES], *feet[2][N_FOOT];

static int32_t ramp(int32_t t, int32_t start, int32_t dur)   // 0..255 as t goes from start to start+dur
{
    if (t <= start) return 0;
    if (t >= start + dur) return 255;
    return 255 * (t - start) / dur;
}

static lv_obj_t *text[3];

// LVGL repaints an object every time a style is set, even to the same value. Only touch what really changed,
// otherwise a big image (the lettering) gets redrawn on every frame and the animation stutters.
static void setOpa(lv_obj_t *o, int32_t v)
{
    if (lv_obj_get_style_img_opa(o, 0) != v) lv_obj_set_style_img_opa(o, v, 0);
}
static void setY(lv_obj_t *o, int32_t y)
{
    if (lv_obj_get_y(o) != y) lv_obj_set_y(o, y);
}

static int32_t startMs;
static bool started;

static void animate(void *, int32_t)
{
    // T comes from the system tick, not from the animation value: LVGL computes animation values in only 1024
    // steps over the animation length, so a long animation would make T jump instead of run smoothly.
    if (!started) { startMs = lv_tick_get(); started = true; }
    int32_t T = lv_tick_elaps(startMs);
    for (int i = 0; i < 3; i++) setOpa(text[i], ramp(T, TEXT_AT[i], TEXT_FADE));

    for (int i = 0; i < N_RAYS; i++) {                    // intro fade-in times a slow breath between RAY_MIN and 255
        int32_t p = (T + i * RAY_PHASE) % RAY_PERIOD;
        int32_t tri = p < RAY_PERIOD / 2 ? p : RAY_PERIOD - p;                 // 0..RAY_PERIOD/2..0
        int32_t breath = RAY_MIN + (255 - RAY_MIN) * tri * 2 / RAY_PERIOD;
        setOpa(rays[i], ramp(T, RAY_IN_AT + i * RAY_IN_STEP, RAY_IN_FADE) * breath / 255);
    }

    int32_t n = T - INTRO_MS;                              // time since the intro ended; feet and dashes wait for it
    const logo_piece_t *feetData[2] = {wandelgekkies_left_foot, wandelgekkies_right_foot};
    for (int f = 0; f < 2; f++) {
        int32_t since = n - f * STEP_OFFSET;               // the right foot joins one step later
        int32_t p = since >= 0 ? since % STEP_CYCLE : -1;  // where this foot is in its step; -1 = not started yet
        int32_t away = 255 - ramp(p, STEP_SHOW - STEP_FADE_OUT, STEP_FADE_OUT);        // fades out at the end of the step
        for (int i = 0; i < N_FOOT; i++) {
            int32_t start = i ? TOE_START + (i - 1) * TOE_DELAY : 0;                   // sole first, toes after it
            int32_t in = p < 0 ? 0 : ramp(p, start, i ? TOE_FADE : STEP_FADE_IN);
            setOpa(feet[f][i], in * away / 255);
            if (i) setY(feet[f][i], feetData[f][i].y + TOE_POP * (255 - in) / 255);   // toes pop up into place
        }
    }

    int32_t pos = (T % DASH_CYCLE) * N_DASHES * 1000 / DASH_CYCLE;   // light position along the line, 1000 per dash
    for (int i = 0; i < N_DASHES; i++) {
        int32_t d = (pos - i * 1000 + N_DASHES * 1000) % (N_DASHES * 1000);   // how far the light is past this dash
        int32_t glow = d < DASH_TAIL * 1000 ? 255 - (255 - DASH_MIN) * d / (DASH_TAIL * 1000) : DASH_MIN;
        setOpa(dashes[i], ramp(T, DASH_IN_AT + i * DASH_IN_STEP, DASH_IN_FADE) * glow / 255);
    }
}

static lv_obj_t *piece(lv_obj_t *parent, const lv_img_dsc_t *img, int x, int y, lv_opa_t opa)
{
    lv_obj_t *o = lv_img_create(parent);
    lv_img_set_src(o, img);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_img_recolor(o, lv_color_white(), 0);          // alpha-only image: drawn in white
    lv_obj_set_style_img_recolor_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_img_opa(o, opa, 0);                           // image opacity: no off-screen buffer needed
    return o;
}

lv_obj_t *wandelgekkiesScreen(lv_event_cb_t onTap)
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xFDAF0F), 0);   // #fdaf0f
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scr, onTap, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *logo = lv_obj_create(scr);                         // holds all layers, centred on the screen
    lv_obj_remove_style_all(logo);
    lv_obj_set_size(logo, LOGO_W, LOGO_H);
    lv_obj_center(logo);
    lv_obj_clear_flag(logo, LV_OBJ_FLAG_CLICKABLE);              // taps go to the screen

    for (int i = 0; i < 3; i++)
        text[i] = piece(logo, wandelgekkies_text[i].img, wandelgekkies_text[i].x, wandelgekkies_text[i].y, LV_OPA_TRANSP);
    for (int i = 0; i < N_RAYS; i++)
        rays[i] = piece(logo, wandelgekkies_rays[i].img, wandelgekkies_rays[i].x, wandelgekkies_rays[i].y, LV_OPA_TRANSP);
    for (int i = 0; i < N_DASHES; i++)
        dashes[i] = piece(logo, wandelgekkies_dashes[i].img, wandelgekkies_dashes[i].x, wandelgekkies_dashes[i].y, LV_OPA_TRANSP);
    const logo_piece_t *feetData[2] = {wandelgekkies_left_foot, wandelgekkies_right_foot};
    for (int f = 0; f < 2; f++)
        for (int i = 0; i < N_FOOT; i++)
            feet[f][i] = piece(logo, feetData[f][i].img, feetData[f][i].x, feetData[f][i].y, LV_OPA_TRANSP);

    started = false;                                             // intro starts when the first frame runs
    lv_anim_t a;
    lv_anim_init(&a);
    // Attach to the logo container, NOT the screen: lv_scr_load_anim() removes animations of the screen it loads.
    // The animation is deleted automatically together with the container.
    lv_anim_set_var(&a, logo);
    lv_anim_set_exec_cb(&a, animate);
    lv_anim_set_values(&a, 0, 1000);                              // value is ignored; this only triggers every frame
    lv_anim_set_time(&a, 1000);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
    return scr;
}
