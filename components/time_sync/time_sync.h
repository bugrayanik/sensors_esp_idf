#ifndef TIME_SYNC_H
#define TIME_SYNC_H

#include "esp_err.h"
#include <stdbool.h>
#include <time.h>

// SNTP Configuration
#define SNTP_SERVER_PRIMARY     "pool.ntp.org"
#define SNTP_SERVER_SECONDARY   "time.google.com"
#define SNTP_SERVER_TERTIARY    "time.cloudflare.com"

// Timezone Configuration (Change this to your timezone)
// Examples:
// UTC: "UTC0"
// EST (New York): "EST5EDT,M3.2.0/2,M11.1.0"
// PST (Los Angeles): "PST8PDT,M3.2.0,M11.1.0"
// CET (Central Europe): "CET-1CEST,M3.5.0,M10.5.0/3"
// JST (Japan): "JST-9"
// CST (China): "CST-8"
#define TIMEZONE                "UTC0"

/**
 * @brief Initialize SNTP time synchronization
 *
 * This function:
 * - Configures SNTP servers
 * - Sets timezone
 * - Starts automatic time synchronization
 *
 * @return ESP_OK on success, ESP_FAIL otherwise
 */
esp_err_t time_sync_init(void);

/**
 * @brief Check if time is synchronized
 *
 * @return true if time has been synchronized with SNTP server, false otherwise
 */
bool time_is_synced(void);

/**
 * @brief Wait for time synchronization to complete
 *
 * Blocks until time is synchronized or timeout occurs
 *
 * @param timeout_sec Maximum time to wait in seconds (0 for infinite)
 * @return ESP_OK if time is synced, ESP_ERR_TIMEOUT if timeout occurs
 */
esp_err_t time_wait_for_sync(int timeout_sec);

/**
 * @brief Get current time as formatted string
 *
 * @param buffer Buffer to store formatted time string
 * @param size Size of buffer
 * @param format strftime format string (e.g., "%Y-%m-%d %H:%M:%S")
 *
 * @return ESP_OK on success, ESP_FAIL if time not synced
 */
esp_err_t time_get_formatted(char *buffer, size_t size, const char *format);

/**
 * @brief Get current timestamp (Unix epoch seconds)
 *
 * @return Current timestamp, or 0 if time not synced
 */
time_t time_get_timestamp(void);

#endif // TIME_SYNC_H
