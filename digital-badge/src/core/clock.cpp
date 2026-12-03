#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <time.h>
#include "clock.h"
#include "secrets.h"

static const char *TZ_NL = "CET-1CEST,M3.5.0,M10.5.0/3";   // Europe/Amsterdam
static const uint32_t GIVE_UP_MS = 30000;                   // stop trying after this

// Runs on its own task so the screen and touch never wait for WiFi. It only sets the system clock,
// it never touches LVGL.
static void syncTask(void *)
{
    WiFiMulti wifi;
    if (*WIFI_HOME_SSID)  wifi.addAP(WIFI_HOME_SSID, WIFI_HOME_PASS);
    if (*WIFI_PHONE_SSID) wifi.addAP(WIFI_PHONE_SSID, WIFI_PHONE_PASS);

    WiFi.mode(WIFI_STA);
    uint32_t start = millis();
    while (millis() - start < GIVE_UP_MS) {
        if (wifi.run(8000) == WL_CONNECTED) {
            configTzTime(TZ_NL, "pool.ntp.org", "time.google.com");
            struct tm t;
            if (getLocalTime(&t, 10000)) break;              // time is set
        }
        delay(500);
    }
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);                                    // radio off: saves battery, the clock keeps running
    vTaskDelete(nullptr);
}

void clockBegin()
{
    if (!*WIFI_HOME_SSID && !*WIFI_PHONE_SSID) return;      // no networks configured
    xTaskCreatePinnedToCore(syncTask, "timeSync", 8192, nullptr, 1, nullptr, 0);
}

bool clockNow(int &hour, int &minute)
{
    if (time(nullptr) < 1700000000) return false;           // not set yet (before Nov 2023)
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    hour = t.tm_hour;
    minute = t.tm_min;
    return true;
}
