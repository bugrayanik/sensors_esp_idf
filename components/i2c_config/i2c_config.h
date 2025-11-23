#ifndef I2C_CONFIG_H
#define I2C_CONFIG_H

#include "driver/i2c.h"
#include "esp_err.h"

// T-Display S3 I2C Configuration
// Try these if 43/44 don't work: GPIO17 (SCL) and GPIO18 (SDA)
#define I2C_MASTER_SDA_IO           18      /*!< GPIO number for I2C master data  */
#define I2C_MASTER_SCL_IO           17      /*!< GPIO number for I2C master clock */
#define I2C_MASTER_NUM              I2C_NUM_0   /*!< I2C port number */
#define I2C_MASTER_FREQ_HZ          100000      /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE   0           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE   0           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_TIMEOUT_MS       1000

// Sensor I2C Addresses
#define HM3301_ADDR                 0x40    /*!< HM3301 PM2.5 sensor address */
#define BME688_ADDR                 0x77    /*!< BME688 environmental sensor address (primary) */
#define BME688_ADDR_ALT             0x76    /*!< BME688 environmental sensor address (alternative) */
#define SCD41_ADDR                  0x62    /*!< SCD41 CO2 sensor address */

/**
 * @brief Initialize I2C master
 */
esp_err_t i2c_master_init(void);

/**
 * @brief Write data to I2C device
 */
esp_err_t i2c_write_to_device(i2c_port_t i2c_num, uint8_t device_addr,
                              const uint8_t *write_buffer, size_t write_size);

/**
 * @brief Read data from I2C device
 */
esp_err_t i2c_read_from_device(i2c_port_t i2c_num, uint8_t device_addr,
                               uint8_t *read_buffer, size_t read_size);

/**
 * @brief Write then read from I2C device
 */
esp_err_t i2c_write_read_device(i2c_port_t i2c_num, uint8_t device_addr,
                                const uint8_t *write_buffer, size_t write_size,
                                uint8_t *read_buffer, size_t read_size);

/**
 * @brief Scan I2C bus and print all detected devices
 *
 * Useful for debugging I2C issues
 */
void i2c_scan_bus(void);

/**
 * @brief Check if a device is present on the I2C bus
 *
 * @param device_addr 7-bit I2C device address
 * @return true if device responds, false otherwise
 */
bool i2c_device_present(uint8_t device_addr);

#endif // I2C_CONFIG_H
