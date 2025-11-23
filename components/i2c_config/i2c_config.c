#include "i2c_config.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "I2C";

esp_err_t i2c_master_init(void)
{
    ESP_LOGI(TAG, "Initializing I2C on port %d", I2C_MASTER_NUM);
    ESP_LOGI(TAG, "  SDA: GPIO%d", I2C_MASTER_SDA_IO);
    ESP_LOGI(TAG, "  SCL: GPIO%d", I2C_MASTER_SCL_IO);
    ESP_LOGI(TAG, "  Frequency: %d Hz", I2C_MASTER_FREQ_HZ);
    ESP_LOGI(TAG, "  Pull-ups: Enabled");

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C param config failed: %s", esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG, "✓ I2C parameters configured");

    err = i2c_driver_install(I2C_MASTER_NUM, conf.mode, I2C_MASTER_RX_BUF_DISABLE,
                            I2C_MASTER_TX_BUF_DISABLE, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed: %s", esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG, "✓ I2C driver installed");

    ESP_LOGI(TAG, "I2C initialized successfully (SDA: GPIO%d, SCL: GPIO%d)",
             I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
    return ESP_OK;
}

esp_err_t i2c_write_to_device(i2c_port_t i2c_num, uint8_t device_addr,
                              const uint8_t *write_buffer, size_t write_size)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, write_buffer, write_size, true);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
    i2c_cmd_link_delete(cmd);

    return ret;
}

esp_err_t i2c_read_from_device(i2c_port_t i2c_num, uint8_t device_addr,
                               uint8_t *read_buffer, size_t read_size)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_READ, true);

    if (read_size > 1) {
        i2c_master_read(cmd, read_buffer, read_size - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, read_buffer + read_size - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
    i2c_cmd_link_delete(cmd);

    return ret;
}

esp_err_t i2c_write_read_device(i2c_port_t i2c_num, uint8_t device_addr,
                                const uint8_t *write_buffer, size_t write_size,
                                uint8_t *read_buffer, size_t read_size)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd, write_buffer, write_size, true);

    i2c_master_start(cmd);  // Repeated start
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_READ, true);

    if (read_size > 1) {
        i2c_master_read(cmd, read_buffer, read_size - 1, I2C_MASTER_ACK);
    }
    i2c_master_read_byte(cmd, read_buffer + read_size - 1, I2C_MASTER_NACK);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(i2c_num, cmd, pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS));
    i2c_cmd_link_delete(cmd);

    return ret;
}

bool i2c_device_present(uint8_t device_addr)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (device_addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);

    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(50));
    i2c_cmd_link_delete(cmd);

    return (ret == ESP_OK);
}

void i2c_scan_bus(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Starting I2C bus scan...");
    ESP_LOGI(TAG, "Scanning addresses 0x08 to 0x77");
    ESP_LOGI(TAG, "========================================");

    int found_devices = 0;

    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (i2c_device_present(addr)) {
            ESP_LOGI(TAG, "  --> Found device at address 0x%02X", addr);
            found_devices++;
        }
    }

    ESP_LOGI(TAG, "========================================");
    if (found_devices == 0) {
        ESP_LOGW(TAG, "No I2C devices found!");
        ESP_LOGW(TAG, "Possible issues:");
        ESP_LOGW(TAG, "  1. Sensors not physically connected");
        ESP_LOGW(TAG, "  2. Wrong I2C pins (current: SDA=GPIO%d, SCL=GPIO%d)",
                 I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
        ESP_LOGW(TAG, "  3. Missing pull-up resistors");
        ESP_LOGW(TAG, "  4. Faulty wiring or sensors");
    } else {
        ESP_LOGI(TAG, "Found %d device(s) on I2C bus", found_devices);
        ESP_LOGI(TAG, "Expected devices:");
        ESP_LOGI(TAG, "  - HM3301 at 0x%02X", HM3301_ADDR);
        ESP_LOGI(TAG, "  - BME688 at 0x%02X (or 0x76)", BME688_ADDR);
        ESP_LOGI(TAG, "  - SCD41 at 0x%02X", SCD41_ADDR);
    }
    ESP_LOGI(TAG, "========================================");
}
