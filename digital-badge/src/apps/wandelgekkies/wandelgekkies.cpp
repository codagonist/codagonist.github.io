#include "wandelgekkies.h"

lv_obj_t *wandelgekkiesScreen(lv_event_cb_t onTap)
{
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xFDAF0F), 0);   // #fdaf0f
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(scr, onTap, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *logo = lv_img_create(scr);
    lv_img_set_src(logo, &wandelgekkies_logo);
    // alpha-only image: it is drawn in the recolor colour
    lv_obj_set_style_img_recolor(logo, lv_color_white(), 0);
    lv_obj_set_style_img_recolor_opa(logo, LV_OPA_COVER, 0);
    lv_obj_center(logo);
    return scr;
}
