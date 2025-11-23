/**
 * SCD41 Driver Wrapper using Sensirion SCD4x Sensor API
 *
 * This is a wrapper around the official Sensirion SCD4x Sensor API
 * https://github.com/Sensirion/raspberry-pi-i2c-scd4x
 */

#include "scd41.h"
#include "scd4x_i2c.h"
#include "sensirion_i2c_hal.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "SCD41";

// Track initialization state
static bool initialized = false;

esp_err_t scd41_init(void)
{
    ESP_LOGI(TAG, "Initializing SCD41 sensor using Sensirion API...");

    int16_t error;

    // Initialize Sensirion I2C HAL
    sensirion_i2c_hal_init();

    // Initialize SCD4x driver with SCD41 I2C address (0x62)
    scd4x_init(SCD41_I2C_ADDR_62);

    // Stop any ongoing measurements first
    error = scd4x_stop_periodic_measurement();
    if (error) {
        ESP_LOGW(TAG, "Failed to stop periodic measurement: %d", error);
    }

    // Wait for stop command to complete (500ms as per datasheet)
    vTaskDelay(pdMS_TO_TICKS(500));

    // Read serial number to verify communication
    uint64_t serial_number;
    error = scd4x_get_serial_number(&serial_number);
    if (error) {
        ESP_LOGE(TAG, "Failed to read serial number: %d", error);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "SCD41 serial number: 0x%012llX", serial_number);

    initialized = true;
    ESP_LOGI(TAG, "SCD41 initialized successfully (Sensirion API v1.1.0)");

    return ESP_OK;
}

bool scd41_is_ready(void)
{
    return initialized;
}

esp_err_t scd41_start_periodic_measurement(void)
{
    ESP_LOGI(TAG, "Starting periodic measurement...");

    int16_t error = scd4x_start_periodic_measurement();
    if (error) {
        ESP_LOGE(TAG, "Failed to start periodic measurement: %d", error);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Periodic measurement started (first data available in ~5 seconds)");
    return ESP_OK;
}

esp_err_t scd41_stop_periodic_measurement(void)
{
    ESP_LOGI(TAG, "Stopping periodic measurement...");

    int16_t error = scd4x_stop_periodic_measurement();
    if (error) {
        ESP_LOGE(TAG, "Failed to stop periodic measurement: %d", error);
        return ESP_FAIL;
    }

    // Wait for command to complete
    vTaskDelay(pdMS_TO_TICKS(500));

    return ESP_OK;
}

esp_err_t scd41_get_data_ready_status(bool *ready)
{
    if (ready == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int16_t error = scd4x_get_data_ready_status(ready);
    if (error) {
        ESP_LOGE(TAG, "Failed to get data ready status: %d", error);
        return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t scd41_read_measurement(scd41_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Check if data is ready
    bool ready = false;
    int16_t error = scd4x_get_data_ready_status(&ready);
    if (error) {
        ESP_LOGE(TAG, "Failed to check data ready status: %d", error);
        return ESP_FAIL;
    }

    if (!ready) {
        ESP_LOGD(TAG, "Data not ready yet");
        return ESP_ERR_NOT_FOUND;
    }

    // Read measurement using Sensirion API
    // The API returns converted values directly (no manual conversion needed)
    uint16_t co2;
    float temperature;
    float humidity;

    error = scd4x_read_measurement(&co2, &temperature, &humidity);
    if (error) {
        ESP_LOGE(TAG, "Failed to read measurement: %d", error);
        return ESP_FAIL;
    }

    // Copy data to output structure
    data->co2 = co2;
    data->temperature = temperature;
    data->humidity = humidity;

    ESP_LOGD(TAG, "CO2: %d ppm, Temp: %.2f°C, Humidity: %.2f%%",
             data->co2, data->temperature, data->humidity);

    return ESP_OK;
}
