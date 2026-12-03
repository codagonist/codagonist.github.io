#pragma once
#include <lvgl.h>

// Logo cut into layers by tools/make_logo_layers.py. x/y = position inside the 300x205 logo.
typedef struct {
    const lv_img_dsc_t *img;
    int16_t x, y;
} logo_piece_t;

#define LOGO_W 300
#define LOGO_H 205

#ifdef __cplusplus
extern "C" {
#endif
extern const logo_piece_t wandelgekkies_text[3];       // lettering: "de", "Wandelgekkies", "Rotterdam"
extern const logo_piece_t wandelgekkies_rays[5];        // left to right
extern const logo_piece_t wandelgekkies_dashes[15];     // left to right
extern const logo_piece_t wandelgekkies_left_foot[6];   // sole first, then 5 toes (big toe first)
extern const logo_piece_t wandelgekkies_right_foot[6];
#ifdef __cplusplus
}
#endif
