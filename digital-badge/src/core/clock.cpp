#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <time.h>
#include "clock.h"
#include "secrets.h"

static const char *TZ_NL = "CET-1CEST,M3.5.0,M10.5.0/3";   // Europe/Amsterdam
static const uint32_t GIVE_UP_MS = 30000;                   // one attempt lasts at most this long
static const uint32_t RETRY_MS   = 5 * 60 * 1000;           // pause between attempts (radio off)
static const int      TRIES      = 6;                       // then stop for good: no known network around, save the battery

// Runs on its own task so the screen and touch never wait for WiFi. It only sets the system clock,
// it never touches LVGL.
static void syncTask(void *)
{
    WiFiMulti wifi;
    if (*WIFI_HOME_SSID)  wifi.addAP(WIFI_HOME_SSID, WIFI_HOME_PASS);
    if (*WIFI_PHONE_SSID) wifi.addAP(WIFI_PHONE_SSID, WIFI_PHONE_PASS);

    for (int i = 0; i < TRIES; i++) {
        WiFi.mode(WIFI_STA);
        bool ok = false;
        uint32_t start = millis();
        while (!ok && millis() - start < GIVE_UP_MS) {
            if (wifi.run(8000) == WL_CONNECTED) {
                configTzTime(TZ_NL, "pool.ntp.org", "time.google.com");
                struct tm t;
                ok = getLocalTime(&t, 10000);                // time is set
            }
            if (!ok) delay(500);
        }
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);                                // radio off: saves battery, the clock keeps running
        if (ok) break;
        delay(RETRY_MS);
    }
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
