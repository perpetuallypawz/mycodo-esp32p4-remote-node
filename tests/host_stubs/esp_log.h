#pragma once

#define ESP_LOG_INFO 3
#define ESP_LOGI host_discard_log
#define ESP_LOGW host_discard_log
#define ESP_LOGE host_discard_log

static inline void host_discard_log(const char *tag, const char *format, ...)
{
    (void)tag;
    (void)format;
}

static inline void esp_log_level_set(const char *tag, int level)
{
    (void)tag;
    (void)level;
}
