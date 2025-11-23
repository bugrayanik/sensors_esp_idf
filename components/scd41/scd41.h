#ifndef SCD41_H
#define SCD41_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief SCD41 sensor data structure
 */
typedef struct {
    uint16_t co2;        // CO2 concentration in ppm
    float temperature;   // Temperature in °C
    float humidity;      // Relative humidity in %RH
} scd41_data_t;

/**
 * @brief Initialize SCD41 sensor
 * @return ESP_OK on success
 */
esp_err_t scd41_init(void);

/**
 * @brief Start periodic measurement
 * @return ESP_OK on success
 */
esp_err_t scd41_start_periodic_measurement(void);

/**
 * @brief Stop periodic measurement
 * @return ESP_OK on success
 */
esp_err_t scd41_stop_periodic_measurement(void);

/**
 * @brief Read measurement data from SCD41
 * @param data Pointer to data structure to fill
 * @return ESP_OK on success, ESP_ERR_NOT_FOUND if data not ready
 */
esp_err_t scd41_read_measurement(scd41_data_t *data);

/**
 * @brief Check if data is ready to be read
 * @param ready Pointer to bool to store result
 * @return ESP_OK on success
 */
esp_err_t scd41_get_data_ready_status(bool *ready);

/**
 * @brief Check if SCD41 sensor is ready
 * @return true if sensor is ready, false otherwise
 */
bool scd41_is_ready(void);

#endif // SCD41_H
