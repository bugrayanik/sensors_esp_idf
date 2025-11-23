#include "i2c_pin_scanner.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "I2C_SCANNER";

typedef struct {
    int sda;
    int scl;
    const char *description;
} i2c_pin_combo_t;

// Common I2C pin combinations for T-Display S3 and ESP32-S3
static const i2c_pin_combo_t pin_combos[] = {
    {43, 44, "Default T-Display S3"},
    {18, 17, "Alternative Grove connector"},
    {8, 9, "Grove connector variant"},
    {21, 22, "Standard ESP32"},
    {6, 7, "Alternative pins"},
    {15, 16, "Extended pins"},
};

static bool test_i2c_pins(int sda, int scl, int *device_count)
{
    // Deinitialize current I2C if any
    i2c_driver_delete(I2C_NUM_0);
    vTaskDelay(pdMS_TO_TICKS(100));

    // Configure I2C with test pins
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = 100000,
    };

    esp_err_t ret = i2c_param_config(I2C_NUM_0, &conf);
    if (ret != ESP_OK) {
        return false;
    }

    ret = i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
    if (ret != ESP_OK) {
        return false;
    }

    // Scan for devices
    int found = 0;
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
        i2c_master_stop(cmd);

        ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(50));
        i2c_cmd_link_delete(cmd);

        if (ret == ESP_OK) {
            found++;
        }
    }

    *device_count = found;
    return (found > 0);
}

void i2c_scan_pin_combinations(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "🔍 Scanning I2C Pin Combinations...");
    ESP_LOGI(TAG, "========================================");

    int num_combos = sizeof(pin_combos) / sizeof(pin_combos[0]);
    bool found_any = false;

    for (int i = 0; i < num_combos; i++) {
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "Testing: SDA=GPIO%d, SCL=GPIO%d (%s)",
                 pin_combos[i].sda, pin_combos[i].scl, pin_combos[i].description);

        int device_count = 0;
        bool success = test_i2c_pins(pin_combos[i].sda, pin_combos[i].scl, &device_count);

        if (success && device_count > 0) {
            ESP_LOGI(TAG, "✓ FOUND %d device(s)!", device_count);
            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "╔════════════════════════════════════════╗");
            ESP_LOGI(TAG, "║  CORRECT PINS FOUND!                   ║");
            ESP_LOGI(TAG, "║  SDA: GPIO%-2d                          ║", pin_combos[i].sda);
            ESP_LOGI(TAG, "║  SCL: GPIO%-2d                          ║", pin_combos[i].scl);
            ESP_LOGI(TAG, "║  Description: %-24s ║", pin_combos[i].description);
            ESP_LOGI(TAG, "╚════════════════════════════════════════╝");
            ESP_LOGI(TAG, "");

            // Now scan and show which addresses have devices
            ESP_LOGI(TAG, "Devices found at addresses:");
            for (uint8_t addr = 0x08; addr < 0x78; addr++) {
                i2c_cmd_handle_t cmd = i2c_cmd_link_create();
                i2c_master_start(cmd);
                i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
                i2c_master_stop(cmd);

                esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(50));
                i2c_cmd_link_delete(cmd);

                if (ret == ESP_OK) {
                    ESP_LOGI(TAG, "  → 0x%02X", addr);
                }
            }

            found_any = true;

            ESP_LOGI(TAG, "");
            ESP_LOGW(TAG, "⚠️  UPDATE i2c_config.h WITH THESE VALUES:");
            ESP_LOGW(TAG, "    #define I2C_MASTER_SDA_IO    %d", pin_combos[i].sda);
            ESP_LOGW(TAG, "    #define I2C_MASTER_SCL_IO    %d", pin_combos[i].scl);

            break; // Found the right pins, stop scanning
        } else {
            ESP_LOGD(TAG, "✗ No devices found");
        }
    }

    if (!found_any) {
        ESP_LOGE(TAG, "");
        ESP_LOGE(TAG, "========================================");
        ESP_LOGE(TAG, "❌ NO DEVICES FOUND ON ANY PIN COMBO!");
        ESP_LOGE(TAG, "========================================");
        ESP_LOGE(TAG, "Possible issues:");
        ESP_LOGE(TAG, "  1. Grove hub not connected/powered");
        ESP_LOGE(TAG, "  2. Sensors not connected to Grove hub");
        ESP_LOGE(TAG, "  3. Grove cable not fully inserted");
        ESP_LOGE(TAG, "  4. Check Grove hub has power LED on");
    }

    ESP_LOGI(TAG, "========================================");
}
