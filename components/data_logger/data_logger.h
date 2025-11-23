#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include "esp_err.h"
#include "hm3301.h"
#include "bme688.h"
#include "scd41.h"

/**
 * @brief Initialize data logger (creates log file on SD or SPIFFS if available)
 */
esp_err_t data_logger_init(void);

/**
 * @brief Log sensor reading with timestamp
 *
 * @param pm_data PM2.5 data (can be NULL)
 * @param env_data Environmental data (can be NULL)
 * @param co2_data CO2 data (can be NULL)
 */
void data_logger_log_reading(const hm3301_data_t *pm_data,
                              const bme688_data_t *env_data,
                              const scd41_data_t *co2_data);

/**
 * @brief Print statistics (min/max/avg) from logged data
 */
void data_logger_print_stats(void);

/**
 * @brief Export data as CSV to console (for copying to Excel/Google Sheets)
 */
void data_logger_export_csv(void);

#endif // DATA_LOGGER_H
