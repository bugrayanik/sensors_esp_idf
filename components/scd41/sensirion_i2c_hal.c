/*
 * ESP-IDF I2C HAL implementation for Sensirion sensors
 * Provides the hardware abstraction layer required by Sensirion sensor APIs
 */

#include "sensirion_i2c_hal.h"
#include "i2c_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/**
 * Select the current i2c bus by index.
 * We only have one I2C bus, so this is a no-op.
 */
int16_t sensirion_i2c_hal_select_bus(uint8_t bus_idx)
{
    // Single bus setup - always return success
    return 0;
}

/**
 * Initialize I2C hardware.
 * Already initialized by i2c_config component, so this is a no-op.
 */
void sensirion_i2c_hal_init(void)
{
    // I2C already initialized by i2c_master_init()
}

/**
 * Release I2C resources.
 * We don't de-initialize I2C as it's shared with other sensors.
 */
void sensirion_i2c_hal_free(void)
{
    // No cleanup needed - I2C is shared
}

/**
 * Execute one read transaction on the I2C bus.
 *
 * @param address 7-bit I2C address to read from
 * @param data    pointer to the buffer where the data is to be stored
 * @param count   number of bytes to read
 * @returns 0 on success, error code otherwise
 */
int8_t sensirion_i2c_hal_read(uint8_t address, uint8_t* data, uint8_t count)
{
    esp_err_t ret = i2c_read_from_device(I2C_MASTER_NUM, address, data, count);
    return (ret == ESP_OK) ? 0 : -1;
}

/**
 * Execute one write transaction on the I2C bus.
 *
 * @param address 7-bit I2C address to write to
 * @param data    pointer to the buffer containing the data to write
 * @param count   number of bytes to send
 * @returns 0 on success, error code otherwise
 */
int8_t sensirion_i2c_hal_write(uint8_t address, const uint8_t* data, uint8_t count)
{
    esp_err_t ret = i2c_write_to_device(I2C_MASTER_NUM, address, (uint8_t*)data, count);
    return (ret == ESP_OK) ? 0 : -1;
}

/**
 * Sleep for a given number of microseconds.
 * Convert to milliseconds and use FreeRTOS delay (round up).
 *
 * @param useconds the sleep time in microseconds
 */
void sensirion_i2c_hal_sleep_usec(uint32_t useconds)
{
    // Convert microseconds to milliseconds, rounding up
    uint32_t ms = (useconds + 999) / 1000;

    if (ms == 0) {
        // For very short delays, still delay at least 1 tick
        vTaskDelay(1);
    } else {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }
}
