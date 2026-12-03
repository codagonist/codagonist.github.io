#include "wandelgekkies.h"
#include "wandelgekkies_logo_layers.h"

// One master animation runs a clock t = 0..LOOP_MS and sets the opacity of every piece from it.
// Tweak the timing below (all values in milliseconds).
static const int32_t LOOP_MS    = 12000;
static const int32_t FADE_IN    = 500;     // a piece fades in over this long
static const int32_t FOOT_AT[2] = {500, 2200};   // when each foot starts
static const int32_t TOE_DELAY  = 150;     // toes appear one after another after their sole
static const int32_t DASH_AT    = 4000;    // first dash
static const int32_t DASH_STEP  = 250;     // pause between dashes
static const int32_t FADE_OUT_AT = 10000;  // feet and dashes fade out together
static const int32_t FADE_OUT   = 1200;
static const int32_t RAY_PERIOD = 4000;    // sun rays slowly breathe; LOOP_MS must be a multiple of this
static const int32_t RAY_PHASE  = 600;     // offset between rays
static const int32_t RAY_MIN    = 110;     // dimmest a ray gets (0..255)

static const int N_RAYS = 5, N_DASHES = 15, N_FOOT = 6;
static lv_obj_t *rays[N_RAYS], *dashes[N_DASHES], *feet[2][N_FOOT];

static int32_t ramp(int32_t t, int32_t start, int32_t dur)   // 0..255 as t goes from start to start+dur
{
    if (t <= start) return 0;
    if (t >= start + dur) return 255;
    return 255 * (t - start) / dur;
}

static void animate(void *, int32_t t)
{
    int32_t out = 255 - ramp(t, FADE_OUT_AT, FADE_OUT);   // common fade-out at the end of the loop

    for (int f = 0; f < 2; f++)
        for (int i = 0; i < N_FOOT; i++) {
            int32_t start = FOOT_AT[f] + (i ? 400 + (i - 1) * TOE_DELAY : 0);   // sole first, toes after it
            lv_obj_set_style_img_opa(feet[f][i], ramp(t, start, FADE_IN) * out / 255, 0);
        }
    for (int i = 0; i < N_DASHES; i++)
        lv_obj_set_style_img_opa(dashes[i], ramp(t, DASH_AT + i * DASH_STEP, FADE_IN) * out / 255, 0);

    for (int i = 0; i < N_RAYS; i++) {                    // triangle wave between RAY_MIN and 255
        int32_t p = (t + i * RAY_PHASE) % RAY_PERIOD;
        int32_t tri = p < RAY_PERIOD / 2 ? p : RAY_PERIOD - p;                 // 0..RAY_PERIOD/2..0
        lv_obj_set_style_img_opa(rays[i], RAY_MIN + (255 - RAY_MIN) * tri * 2 / RAY_PERIOD, 0);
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

    piece(logo, &wandelgekkies_base, 0, 0, LV_OPA_COVER);
    for (int i = 0; i < N_RAYS; i++)
        rays[i] = piece(logo, wandelgekkies_rays[i].img, wandelgekkies_rays[i].x, wandelgekkies_rays[i].y, LV_OPA_COVER);
    for (int i = 0; i < N_DASHES; i++)
        dashes[i] = piece(logo, wandelgekkies_dashes[i].img, wandelgekkies_dashes[i].x, wandelgekkies_dashes[i].y, LV_OPA_TRANSP);
    const logo_piece_t *feetData[2] = {wandelgekkies_left_foot, wandelgekkies_right_foot};
    for (int f = 0; f < 2; f++)
        for (int i = 0; i < N_FOOT; i++)
            feet[f][i] = piece(logo, feetData[f][i].img, feetData[f][i].x, feetData[f][i].y, LV_OPA_TRANSP);

    lv_anim_t a;
    lv_anim_init(&a);
    // Attach to the logo container, NOT the screen: lv_scr_load_anim() removes animations of the screen it loads.
    // The animation is deleted automatically together with the container.
    lv_anim_set_var(&a, logo);
    lv_anim_set_exec_cb(&a, animate);
    lv_anim_set_values(&a, 0, LOOP_MS);
    lv_anim_set_time(&a, LOOP_MS);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
    return scr;
}
