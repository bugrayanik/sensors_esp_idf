#ifndef POWER_MONITOR_H
#define POWER_MONITOR_H

#include "esp_err.h"

/**
 * @brief Check system voltages and power status
 */
void power_monitor_check(void);

/**
 * @brief Read USB voltage (if connected)
 * @return Voltage in millivolts, or 0 if not available
 */
uint32_t power_get_usb_voltage_mv(void);

/**
 * @brief Read battery voltage (if available)
 * @return Voltage in millivolts, or 0 if not available
 */
uint32_t power_get_battery_voltage_mv(void);

#endif // POWER_MONITOR_H
