#ifndef HM3301_H
#define HM3301_H

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief HM3301 PM2.5 sensor data structure
 */
typedef struct {
    uint16_t pm1_0_std;      // PM1.0 concentration unit μg/m³ (standard)
    uint16_t pm2_5_std;      // PM2.5 concentration unit μg/m³ (standard)
    uint16_t pm10_std;       // PM10 concentration unit μg/m³ (standard)
    uint16_t pm1_0_atm;      // PM1.0 concentration unit μg/m³ (atmospheric)
    uint16_t pm2_5_atm;      // PM2.5 concentration unit μg/m³ (atmospheric)
    uint16_t pm10_atm;       // PM10 concentration unit μg/m³ (atmospheric)
} hm3301_data_t;

/**
 * @brief Initialize HM3301 sensor
 * @return ESP_OK on success
 */
esp_err_t hm3301_init(void);

/**
 * @brief Read PM data from HM3301 sensor
 * @param data Pointer to data structure to fill
 * @return ESP_OK on success
 */
esp_err_t hm3301_read_data(hm3301_data_t *data);

/**
 * @brief Check if HM3301 sensor is ready
 * @return true if sensor is ready, false otherwise
 */
bool hm3301_is_ready(void);

#endif // HM3301_H
