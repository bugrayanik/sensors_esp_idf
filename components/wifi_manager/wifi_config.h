#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include "esp_err.h"
#include "esp_event.h"

// WiFi Configuration
#define WIFI_SSID               "241"
#define WIFI_PASS               "Ashash2022"
#define WIFI_MAX_RETRY          5

/**
 * @brief Initialize WiFi and connect to AP
 * @return ESP_OK on success
 */
esp_err_t wifi_init_sta(void);

/**
 * @brief Check if WiFi is connected
 * @return true if connected, false otherwise
 */
bool wifi_is_connected(void);

/**
 * @brief Get WiFi IP address
 * @return IP address as string, or NULL if not connected
 */
const char* wifi_get_ip(void);

#endif // WIFI_CONFIG_H
