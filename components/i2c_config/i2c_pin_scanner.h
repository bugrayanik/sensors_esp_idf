#ifndef I2C_PIN_SCANNER_H
#define I2C_PIN_SCANNER_H

#include "esp_err.h"

/**
 * @brief Scan common I2C pin combinations to find connected devices
 *
 * This will try different GPIO pin combinations commonly used on T-Display S3
 * to find which pins have I2C devices connected (like a Grove hub)
 */
void i2c_scan_pin_combinations(void);

#endif // I2C_PIN_SCANNER_H
