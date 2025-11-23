/**
 * BME688 Driver Wrapper using Bosch Sensortec BME68x API
 *
 * This is a wrapper around the official Bosch BME68x Sensor API
 * https://github.com/BoschSensortec/BME68x-Sensor-API
 */

#include "bme688.h"
#include "bme68x.h"
#include "i2c_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "BME688";

// Bosch API device structure
static struct bme68x_dev bme_dev;
static struct bme68x_conf conf;
static struct bme68x_heatr_conf heatr_conf;

// I2C address (will be detected during init)
static uint8_t bme688_i2c_addr = BME688_ADDR;

/**
 * @brief I2C read function for Bosch API
 */
static BME68X_INTF_RET_TYPE bme68x_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    uint8_t dev_addr = *(uint8_t*)intf_ptr;
    esp_err_t ret = i2c_write_read_device(I2C_MASTER_NUM, dev_addr, &reg_addr, 1, reg_data, len);
    return (ret == ESP_OK) ? BME68X_OK : BME68X_E_COM_FAIL;
}

/**
 * @brief I2C write function for Bosch API
 */
static BME68X_INTF_RET_TYPE bme68x_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    uint8_t dev_addr = *(uint8_t*)intf_ptr;
    uint8_t write_buf[len + 1];
    write_buf[0] = reg_addr;
    memcpy(&write_buf[1], reg_data, len);

    esp_err_t ret = i2c_write_to_device(I2C_MASTER_NUM, dev_addr, write_buf, len + 1);
    return (ret == ESP_OK) ? BME68X_OK : BME68X_E_COM_FAIL;
}

/**
 * @brief Delay function for Bosch API
 */
static void bme68x_delay_us(uint32_t period, void *intf_ptr)
{
    vTaskDelay(pdMS_TO_TICKS((period + 999) / 1000)); // Convert us to ms, round up
}

esp_err_t bme688_init(void)
{
    ESP_LOGI(TAG, "Initializing BME688 sensor using Bosch API...");

    int8_t rslt;

    // Try primary address first (0x77)
    bme688_i2c_addr = BME688_ADDR;
    bme_dev.intf_ptr = &bme688_i2c_addr;
    bme_dev.intf = BME68X_I2C_INTF;
    bme_dev.read = bme68x_i2c_read;
    bme_dev.write = bme68x_i2c_write;
    bme_dev.delay_us = bme68x_delay_us;
    bme_dev.amb_temp = 25; // Ambient temperature in Celsius

    rslt = bme68x_init(&bme_dev);

    if (rslt != BME68X_OK) {
        // Try alternative address (0x76)
        ESP_LOGW(TAG, "Not found at 0x%02X, trying alternative address 0x%02X...",
                 BME688_ADDR, BME688_ADDR_ALT);
        bme688_i2c_addr = BME688_ADDR_ALT;
        rslt = bme68x_init(&bme_dev);

        if (rslt != BME68X_OK) {
            ESP_LOGE(TAG, "BME688 initialization failed: %d", rslt);
            return ESP_FAIL;
        }
    }

    ESP_LOGI(TAG, "BME688 found at address 0x%02X", bme688_i2c_addr);

    // Get current configuration
    rslt = bme68x_get_conf(&conf, &bme_dev);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Failed to get configuration: %d", rslt);
        return ESP_FAIL;
    }

    // Configure oversampling
    conf.os_hum = BME68X_OS_2X;
    conf.os_pres = BME68X_OS_2X;
    conf.os_temp = BME68X_OS_2X;
    conf.filter = BME68X_FILTER_OFF;
    conf.odr = BME68X_ODR_NONE;

    rslt = bme68x_set_conf(&conf, &bme_dev);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Failed to set configuration: %d", rslt);
        return ESP_FAIL;
    }

    // Disable gas heater to prevent self-heating
    // (Gas measurement requires BSEC library)
    heatr_conf.enable = BME68X_DISABLE;
    heatr_conf.heatr_temp = 0;
    heatr_conf.heatr_dur = 0;

    rslt = bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heatr_conf, &bme_dev);
    if (rslt != BME68X_OK) {
        ESP_LOGW(TAG, "Failed to disable heater: %d", rslt);
    }

    ESP_LOGI(TAG, "BME688 initialized successfully (Bosch API v4.4.8, gas heater disabled)");
    return ESP_OK;
}

bool bme688_is_ready(void)
{
    // Check if device responds
    struct bme68x_conf temp_conf;
    int8_t rslt = bme68x_get_conf(&temp_conf, &bme_dev);
    return (rslt == BME68X_OK);
}

esp_err_t bme688_read_data(bme688_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int8_t rslt;
    struct bme68x_data sensor_data;
    uint8_t n_fields;
    uint32_t del_period;

    // Set forced mode (single measurement)
    rslt = bme68x_set_op_mode(BME68X_FORCED_MODE, &bme_dev);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Failed to set forced mode: %d", rslt);
        return ESP_FAIL;
    }

    // Calculate measurement duration
    del_period = bme68x_get_meas_dur(BME68X_FORCED_MODE, &conf, &bme_dev) + (heatr_conf.heatr_dur * 1000);
    bme_dev.delay_us(del_period, bme_dev.intf_ptr);

    // Read sensor data
    rslt = bme68x_get_data(BME68X_FORCED_MODE, &sensor_data, &n_fields, &bme_dev);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Failed to get sensor data: %d", rslt);
        return ESP_FAIL;
    }

    if (n_fields == 0) {
        ESP_LOGW(TAG, "No new data available");
        return ESP_ERR_NOT_FOUND;
    }

    // Check data validity
    if (!(sensor_data.status & BME68X_NEW_DATA_MSK)) {
        ESP_LOGW(TAG, "Data not new");
        return ESP_ERR_INVALID_RESPONSE;
    }

    // Copy data to output structure
    data->temperature = sensor_data.temperature;
    data->humidity = sensor_data.humidity;
    data->pressure = sensor_data.pressure / 100.0f; // Convert Pa to hPa
    data->gas_resistance = sensor_data.gas_resistance;

    ESP_LOGI(TAG, "Compensated: Temp: %.2f°C, Hum: %.2f%%, Press: %.2fhPa, Gas: %.0fΩ",
             data->temperature, data->humidity, data->pressure, data->gas_resistance);

    return ESP_OK;
}
