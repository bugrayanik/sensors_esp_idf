#ifndef BME688_H
#define BME688_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief BME688 sensor data structure
 */
typedef struct {
    float temperature;   // Temperature in °C
    float humidity;      // Humidity in %RH
    float pressure;      // Pressure in hPa
    float gas_resistance; // Gas resistance in Ohms
} bme688_data_t;

/**
 * @brief Initialize BME688 sensor
 * @return ESP_OK on success
 */
esp_err_t bme688_init(void);

/**
 * @brief Read environmental data from BME688
 * @param data Pointer to data structure to fill
 * @return ESP_OK on success
 */
esp_err_t bme688_read_data(bme688_data_t *data);

/**
 * @brief Check if BME688 sensor is ready
 * @return true if sensor is ready, false otherwise
 */
bool bme688_is_ready(void);

#endif // BME688_H
