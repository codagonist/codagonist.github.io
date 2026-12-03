#pragma once

// Starts the XPT2046 touch controller and registers it as an LVGL pointer. Call after displayBegin().
void touchBegin();

// Match touch axes to the display orientation (see displaySetLandscape).
void touchSetLandscape(bool landscape);
