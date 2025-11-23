#include "time_sync.h"
#include "esp_log.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <sys/time.h>

static const char *TAG = "TIME_SYNC";
static bool s_time_synced = false;

/**
 * @brief SNTP time synchronization notification callback
 */
static void time_sync_notification_cb(struct timeval *tv)
{
    s_time_synced = true;

    char strftime_buf[64];
    struct tm timeinfo;
    localtime_r(&tv->tv_sec, &timeinfo);
    strftime(strftime_buf, sizeof(strftime_buf), "%Y-%m-%d %H:%M:%S", &timeinfo);

    ESP_LOGI(TAG, "Time synchronized: %s", strftime_buf);
}

/**
 * @brief Initialize SNTP time synchronization
 */
esp_err_t time_sync_init(void)
{
    ESP_LOGI(TAG, "Initializing SNTP...");

    // Set timezone
    setenv("TZ", TIMEZONE, 1);
    tzset();
    ESP_LOGI(TAG, "Timezone set to: %s", TIMEZONE);

    // Initialize SNTP
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);

    // Configure SNTP servers
    esp_sntp_setservername(0, SNTP_SERVER_PRIMARY);
    esp_sntp_setservername(1, SNTP_SERVER_SECONDARY);
    esp_sntp_setservername(2, SNTP_SERVER_TERTIARY);

    ESP_LOGI(TAG, "SNTP servers: %s, %s, %s",
             SNTP_SERVER_PRIMARY, SNTP_SERVER_SECONDARY, SNTP_SERVER_TERTIARY);

    // Set time synchronization notification callback
    sntp_set_time_sync_notification_cb(time_sync_notification_cb);

    // Start SNTP service
    esp_sntp_init();

    ESP_LOGI(TAG, "SNTP initialized, waiting for time sync...");
    return ESP_OK;
}

/**
 * @brief Check if time is synchronized
 */
bool time_is_synced(void)
{
    return s_time_synced;
}

/**
 * @brief Wait for time synchronization to complete
 */
esp_err_t time_wait_for_sync(int timeout_sec)
{
    int retry = 0;
    const int retry_count = (timeout_sec == 0) ? -1 : (timeout_sec * 2); // Check every 500ms

    while (!s_time_synced && (retry_count < 0 || retry < retry_count)) {
        ESP_LOGI(TAG, "Waiting for time sync... (%d)", retry / 2);
        vTaskDelay(pdMS_TO_TICKS(500));
        retry++;
    }

    if (s_time_synced) {
        ESP_LOGI(TAG, "Time synchronized successfully!");
        return ESP_OK;
    } else {
        ESP_LOGW(TAG, "Time sync timeout after %d seconds", timeout_sec);
        return ESP_ERR_TIMEOUT;
    }
}

/**
 * @brief Get current time as formatted string
 */
esp_err_t time_get_formatted(char *buffer, size_t size, const char *format)
{
    if (!s_time_synced) {
        snprintf(buffer, size, "Time not synced");
        return ESP_FAIL;
    }

    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);

    strftime(buffer, size, format, &timeinfo);
    return ESP_OK;
}

/**
 * @brief Get current timestamp (Unix epoch seconds)
 */
time_t time_get_timestamp(void)
{
    if (!s_time_synced) {
        return 0;
    }

    time_t now;
    time(&now);
    return now;
}
