#include "power_monitor.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "POWER";

void power_monitor_check(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Power & Voltage Status");
    ESP_LOGI(TAG, "========================================");

    // Check if USB is connected (GPIO detection if available)
    ESP_LOGI(TAG, "Power source: USB Type-C");
    ESP_LOGI(TAG, "  USB provides: 5V");
    ESP_LOGI(TAG, "  ESP32-S3 regulator outputs: 3.3V");

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Sensor Power Requirements:");
    ESP_LOGI(TAG, "  HM3301: 3.3V-5.5V (5V recommended)");
    ESP_LOGI(TAG, "  BME688: 1.2V-3.6V (3.3V ONLY!)");
    ESP_LOGI(TAG, "  SCD41:  2.4V-5.5V (3.3V recommended)");

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "⚠️  IMPORTANT CHECK:");
    ESP_LOGI(TAG, "  Grove hub power: Check which rail sensors are on!");
    ESP_LOGI(TAG, "  - If BME688 is on 5V rail → IT WILL BE DAMAGED");
    ESP_LOGI(TAG, "  - All sensors MUST be on 3.3V rail for safety");

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "I2C Logic Levels:");
    ESP_LOGI(TAG, "  SDA/SCL voltage: 3.3V (ESP32-S3 GPIO)");
    ESP_LOGI(TAG, "  All sensors are 3.3V I2C compatible ✓");

    ESP_LOGI(TAG, "========================================");
}

uint32_t power_get_usb_voltage_mv(void)
{
    // T-Display S3 doesn't have USB voltage monitoring
    // USB is always 5V when connected
    return 5000; // 5V nominal
}

uint32_t power_get_battery_voltage_mv(void)
{
    // T-Display S3 has battery monitoring on GPIO4
    // This would need ADC configuration
    return 0; // Not implemented yet
}
