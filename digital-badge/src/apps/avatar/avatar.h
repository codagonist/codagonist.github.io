#pragma once
#include <lvgl.h>

// Full-screen living avatar. A tap on the face makes it react and then calls onDone; a tap below the face calls
// onDone at once. Three quick taps on the face make it angry instead.
lv_obj_t *avatarScreen(void (*onDone)());
