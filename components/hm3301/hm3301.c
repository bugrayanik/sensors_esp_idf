/**
 * HM3301 Driver following Seeed Studio official implementation
 *
 * Based on the official Seeed PM2.5 Sensor Library
 * https://github.com/Seeed-Studio/Seeed_PM2_5_sensor_HM3301
 */

#include "hm3301.h"
#include "i2c_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "HM3301";

// HM3301 Commands (from official Seeed library)
#define HM3301_SELECT_CMD       0x88
#define HM3301_DATA_LEN         29

// Error codes (matching official HM330XErrorCode.h)
#define HM3301_NO_ERROR         0
#define HM3301_ERROR_COMM       -2

/**
 * @brief Select communication mode (I2C)
 * Equivalent to select_comm() in official Seeed library
 */
static esp_err_t hm3301_select_comm(void)
{
    uint8_t cmd = HM3301_SELECT_CMD;
    esp_err_t ret = i2c_write_to_device(I2C_MASTER_NUM, HM3301_ADDR, &cmd, 1);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send select command: %s", esp_err_to_name(ret));
        return ret;
    }

    return ESP_OK;
}

esp_err_t hm3301_init(void)
{
    ESP_LOGI(TAG, "Initializing HM3301 sensor (Seeed official implementation)...");

    // Send select command to put sensor in I2C communication mode
    esp_err_t ret = hm3301_select_comm();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize HM3301: %s", esp_err_to_name(ret));
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(100));  // Wait for sensor to be ready

    ESP_LOGI(TAG, "HM3301 initialized successfully (following Seeed Studio API)");
    return ESP_OK;
}

bool hm3301_is_ready(void)
{
    esp_err_t ret = hm3301_select_comm();
    return (ret == ESP_OK);
}

esp_err_t hm3301_read_data(hm3301_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t buffer[HM3301_DATA_LEN];
    memset(buffer, 0, HM3301_DATA_LEN);

    // Read 29 bytes from sensor (same as Wire.requestFrom(0x40, 29) in official library)
    esp_err_t ret = i2c_read_from_device(I2C_MASTER_NUM, HM3301_ADDR,
                                         buffer, HM3301_DATA_LEN);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read from HM3301: %s", esp_err_to_name(ret));
        return ret;
    }

    // Verify checksum (sum of first 28 bytes mod 256 should equal byte 29)
    uint16_t checksum = 0;
    for (int i = 0; i < HM3301_DATA_LEN - 1; i++) {
        checksum += buffer[i];
    }
    checksum = checksum % 256;

    if (checksum != buffer[HM3301_DATA_LEN - 1]) {
        ESP_LOGW(TAG, "Checksum mismatch (calculated: 0x%02x, received: 0x%02x)",
                 checksum, buffer[HM3301_DATA_LEN - 1]);
        return ESP_ERR_INVALID_CRC;
    }

    // Parse data following official Seeed library pattern:
    // for (int i = 1; i < 8; i++) { value = data[i*2] << 8 | data[i*2+1]; }
    //
    // Byte mapping (from official Seeed implementation):
    // i=1: bytes 2-3   = PM1.0 standard
    // i=2: bytes 4-5   = PM2.5 standard
    // i=3: bytes 6-7   = PM10 standard
    // i=4: bytes 8-9   = PM1.0 atmospheric
    // i=5: bytes 10-11 = PM2.5 atmospheric
    // i=6: bytes 12-13 = PM10 atmospheric

    data->pm1_0_std = (buffer[2] << 8) | buffer[3];
    data->pm2_5_std = (buffer[4] << 8) | buffer[5];
    data->pm10_std  = (buffer[6] << 8) | buffer[7];
    data->pm1_0_atm = (buffer[8] << 8) | buffer[9];
    data->pm2_5_atm = (buffer[10] << 8) | buffer[11];
    data->pm10_atm  = (buffer[12] << 8) | buffer[13];

    ESP_LOGD(TAG, "PM1.0: %d μg/m³, PM2.5: %d μg/m³, PM10: %d μg/m³ (atmospheric)",
             data->pm1_0_atm, data->pm2_5_atm, data->pm10_atm);

    return ESP_OK;
}
