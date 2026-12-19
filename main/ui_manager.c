/* The read-only bench screen reports board state, never Pi-side storage. */
#include "ui_manager.h"

#include "app_config.h"
#include "heartbeat_freshness.h"
#include "ui_status_model.h"
#include "bsp/esp32_p4_wifi6_touch_lcd_7b.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"

#include <stdio.h>
#include <string.h>

#define SCREEN_BG       0x100C14
#define CARD_BG         0x1E1626
#define CARD_BORDER     0x47324B
#define TEXT_PRIMARY    0xFFF4FF
#define TEXT_SECONDARY  0xD4C2D7
#define TEXT_ACCENT     0xFF87D0

#if LV_FONT_MONTSERRAT_18
#define FONT_BODY (&lv_font_montserrat_18)
#else
#define FONT_BODY LV_FONT_DEFAULT
#endif
#if LV_FONT_MONTSERRAT_28
#define FONT_VALUE (&lv_font_montserrat_28)
#else
#define FONT_VALUE LV_FONT_DEFAULT
#endif
#if LV_FONT_MONTSERRAT_36
#define FONT_TITLE (&lv_font_montserrat_36)
#else
#define FONT_TITLE FONT_VALUE
#endif

static const char *TAG = "ui_manager";
static bool s_ui_ready;
static lv_obj_t *s_wifi;
static lv_obj_t *s_mqtt;
static lv_obj_t *s_uptime;
static lv_obj_t *s_heartbeat;
static lv_obj_t *s_heartbeat_age;
#if defined(MYCODO_BENCH_SD_CSV)
static lv_obj_t *s_sd_status;
#endif

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font,
                       uint32_t color, int x, int y, int width)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_width(obj, width);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, text);
    return obj;
}

static lv_obj_t *card(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(CARD_BG), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(CARD_BORDER), 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 16, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static lv_obj_t *metric(lv_obj_t *screen, int x, const char *title, const char *hint)
{
    lv_obj_t *panel = card(screen, x, 140, 304, 138);
    label(panel, title, FONT_BODY, TEXT_ACCENT, 18, 15, 266);
    lv_obj_t *value = label(panel, "", FONT_VALUE, TEXT_PRIMARY, 18, 42, 282);
    label(panel, hint, FONT_BODY, TEXT_SECONDARY, 18, 95, 266);
    return value;
}

static void set_connection(lv_obj_t *obj, ui_link_label_t value)
{
    if (strcmp(lv_label_get_text(obj), value.text) == 0) {
        return;
    }
    const uint32_t color = value.tone == UI_LINK_GOOD ? 0xA2F3C2 :
                           value.tone == UI_LINK_WARN ? 0xFFD484 : TEXT_SECONDARY;
    lv_label_set_text(obj, value.text);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
}

static void sync_locked(const app_state_t *state)
{
    set_connection(s_wifi, ui_status_wifi(state->network_state));
    set_connection(s_mqtt, ui_status_mqtt(state->network_state, state->mqtt_state));

    const int64_t now_us = esp_timer_get_time();
    const heartbeat_freshness_t freshness = heartbeat_freshness(
            ui_status_wifi_ready(state->network_state) && state->mqtt_state == APP_MQTT_CONNECTED,
            state->heartbeat_queued_this_session, state->last_heartbeat_queued_us, now_us);
    ui_link_label_t heartbeat_label = {"Unavailable", UI_LINK_WARN};
    char age[64] = "No current heartbeat";
    switch (freshness) {
    case HEARTBEAT_RECENT:
        heartbeat_label = (ui_link_label_t){"Recent", UI_LINK_GOOD};
        break;
    case HEARTBEAT_STALE:
        heartbeat_label = (ui_link_label_t){"Stale", UI_LINK_WARN};
        break;
    case HEARTBEAT_WAITING:
        heartbeat_label = (ui_link_label_t){"Waiting", UI_LINK_NEUTRAL};
        break;
    case HEARTBEAT_UNAVAILABLE:
        break;
    }
    if (freshness == HEARTBEAT_RECENT || freshness == HEARTBEAT_STALE) {
        snprintf(age, sizeof(age), "Last queued: %" PRIi64 " s ago",
                 (now_us - state->last_heartbeat_queued_us) / INT64_C(1000000));
    }
    set_connection(s_heartbeat, heartbeat_label);
    if (strcmp(lv_label_get_text(s_heartbeat_age), age) != 0) {
        lv_label_set_text(s_heartbeat_age, age);
    }

    char duration[32];
    ui_status_format_uptime((uint64_t)now_us / 1000000U,
                            duration, sizeof(duration));
    if (strcmp(lv_label_get_text(s_uptime), duration) != 0) {
        lv_label_set_text(s_uptime, duration);
    }
}

static void build_locked(const app_state_t *state)
{
    /* The known Waveshare landscape display is 1024 x 600. */
    lv_obj_t *screen = lv_scr_act();
    lv_obj_set_style_bg_color(screen, lv_color_hex(SCREEN_BG), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    label(screen, "PHASE ONE   /   BENCH MODE", FONT_BODY, TEXT_ACCENT, 32, 24, 680);
    label(screen, "Mycodo Remote Node", FONT_TITLE, TEXT_PRIMARY, 32, 54, 840);
    label(screen, state->node_id, FONT_BODY, TEXT_SECONDARY, 34, 105, 430);
#if defined(MYCODO_BENCH_SD_CSV)
    s_sd_status = label(screen, "", FONT_BODY, TEXT_SECONDARY, 480, 105, 512);
#endif
    s_wifi = metric(screen, 32, "WI-FI", "Board network link");
    s_mqtt = metric(screen, 360, "MQTT", "Board to broker");
    s_uptime = metric(screen, 688, "BOARD UPTIME", "Time since startup");

    lv_obj_t *env = card(screen, 32, 298, 960, 155);
    label(env, "ENVIRONMENT", FONT_BODY, TEXT_ACCENT, 18, 14, 900);
    label(env, "Sensor not connected", FONT_VALUE, TEXT_PRIMARY, 18, 46, 900);
    label(env, "Temperature: no reading", FONT_BODY, TEXT_SECONDARY, 18, 101, 432);
    label(env, "Humidity: no reading", FONT_BODY, TEXT_SECONDARY, 490, 101, 430);

    lv_obj_t *note = card(screen, 32, 474, 960, 105);
    label(note, "HEARTBEAT / BOARD ONLY", FONT_BODY, TEXT_ACCENT, 18, 10, 900);
    s_heartbeat = label(note, "", FONT_VALUE, TEXT_PRIMARY, 18, 34, 300);
    s_heartbeat_age = label(note, "", FONT_BODY, TEXT_SECONDARY, 340, 41, 584);
    label(note, "Check Mycodo Live Measurements to confirm readings were saved.",
          FONT_BODY, TEXT_PRIMARY, 18, 73, 906);
    sync_locked(state);
}

esp_err_t ui_manager_init(app_state_t *state)
{
    ESP_RETURN_ON_FALSE(state != NULL, ESP_ERR_INVALID_ARG, TAG, "state is required");
    if (s_ui_ready) {
        return ui_manager_update(state);
    }

    app_state_set_status(state, "starting status screen");
    ESP_RETURN_ON_FALSE(bsp_display_start() != NULL, ESP_FAIL, TAG, "display start failed");
    ESP_RETURN_ON_ERROR(bsp_display_brightness_set(APP_DISPLAY_BOOT_BRIGHTNESS_PERCENT),
                        TAG, "display brightness setup failed");
#if defined(MYCODO_BENCH_SD_CSV)
    const ui_link_label_t sd = ui_status_sd(sd_csv_bench_status());
#endif
    ESP_RETURN_ON_FALSE(bsp_display_lock(APP_DISPLAY_UI_LOCK_TIMEOUT_MS),
                        ESP_ERR_TIMEOUT, TAG, "timed out waiting for LVGL lock");
    build_locked(state);
#if defined(MYCODO_BENCH_SD_CSV)
    set_connection(s_sd_status, sd);
#endif
    bsp_display_unlock();

    app_state_set_status(state, "status screen ready");
    s_ui_ready = true;
    ESP_LOGI(TAG, "Read-only status screen initialized with Waveshare BSP and LVGL");
    return ESP_OK;
}

esp_err_t ui_manager_update(app_state_t *state)
{
    if (!s_ui_ready || state == NULL) {
        return ESP_OK;
    }
#if defined(MYCODO_BENCH_SD_CSV)
    /* Copy before taking the display lock. A skipped refresh can read it again. */
    const ui_link_label_t sd = ui_status_sd(sd_csv_bench_status());
#endif
    if (!bsp_display_lock(APP_DISPLAY_UI_LOCK_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "Skipping UI refresh because the LVGL lock timed out");
        return ESP_OK;
    }
    sync_locked(state);
#if defined(MYCODO_BENCH_SD_CSV)
    set_connection(s_sd_status, sd);
#endif
    bsp_display_unlock();
    return ESP_OK;
}
