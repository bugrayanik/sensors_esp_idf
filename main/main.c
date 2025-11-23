#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"

#include "i2c_config.h"
#include "hm3301.h"
#include "bme688.h"
#include "scd41.h"
#include "wifi_config.h"
#include "mqtt_manager.h"
#include "time_sync.h"
#include "power_monitor.h"
#include "data_logger.h"

static const char *TAG = "MAIN";

// Task handles
static TaskHandle_t sensor_task_handle = NULL;

// Sensor reading interval
#define SENSOR_READ_INTERVAL_MS     5000

static void print_sensor_status(void)
{
    ESP_LOGI(TAG, "=== Sensor Status ===");
    ESP_LOGI(TAG, "HM3301 (PM2.5): %s", hm3301_is_ready() ? "Ready" : "Not Ready");
    ESP_LOGI(TAG, "BME688 (Environmental): %s", bme688_is_ready() ? "Ready" : "Not Ready");
    ESP_LOGI(TAG, "SCD41 (CO2): %s", scd41_is_ready() ? "Ready" : "Not Ready");
    ESP_LOGI(TAG, "WiFi: %s", wifi_is_connected() ? "Connected" : "Disconnected");
    ESP_LOGI(TAG, "MQTT: %s", mqtt_is_connected() ? "Connected" : "Disconnected");
    ESP_LOGI(TAG, "====================");
}

static void sensor_task(void *pvParameters)
{
    hm3301_data_t pm_data;
    bme688_data_t env_data;
    scd41_data_t co2_data;
    bool hm3301_ok = false;
    bool bme688_ok = false;
    bool scd41_ok = false;

    ESP_LOGI(TAG, "Sensor task started");

    // Start SCD41 periodic measurement
    if (scd41_start_periodic_measurement() != ESP_OK) {
        ESP_LOGW(TAG, "Failed to start SCD41 periodic measurement");
    }

    uint32_t iteration = 0;

    while (1) {
        iteration++;

        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "========================================");
        ESP_LOGI(TAG, "  Sensor Reading #%lu", iteration);
        ESP_LOGI(TAG, "========================================");

        // Read HM3301 PM2.5 sensor
        esp_err_t hm3301_ret = hm3301_read_data(&pm_data);
        hm3301_ok = (hm3301_ret == ESP_OK);
        if (hm3301_ok) {
            // Determine air quality based on PM2.5 (EPA AQI standard)
            const char *aqi_level;
            const char *aqi_color;
            if (pm_data.pm2_5_atm <= 12) {
                aqi_level = "GOOD";
                aqi_color = "🟢";
            } else if (pm_data.pm2_5_atm <= 35) {
                aqi_level = "MODERATE";
                aqi_color = "🟡";
            } else if (pm_data.pm2_5_atm <= 55) {
                aqi_level = "UNHEALTHY (Sensitive)";
                aqi_color = "🟠";
            } else if (pm_data.pm2_5_atm <= 150) {
                aqi_level = "UNHEALTHY";
                aqi_color = "🔴";
            } else if (pm_data.pm2_5_atm <= 250) {
                aqi_level = "VERY UNHEALTHY";
                aqi_color = "🟣";
            } else {
                aqi_level = "HAZARDOUS";
                aqi_color = "🟤";
            }

            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "┌─ HM3301 (PM2.5 Sensor) ─────────────────┐");
            ESP_LOGI(TAG, "│ PM1.0:  %5d μg/m³                     │", pm_data.pm1_0_atm);
            ESP_LOGI(TAG, "│ PM2.5:  %5d μg/m³  %s %s", pm_data.pm2_5_atm, aqi_color, aqi_level);
            ESP_LOGI(TAG, "│ PM10:   %5d μg/m³                     │", pm_data.pm10_atm);
            ESP_LOGI(TAG, "└─────────────────────────────────────────┘");

            // Publish to MQTT
            if (mqtt_is_connected()) {
                mqtt_publish_hm3301(&pm_data);
            }
        } else {
            ESP_LOGE(TAG, "❌ HM3301 sensor read failed: %s", esp_err_to_name(hm3301_ret));
        }

        // Read BME688 environmental sensor
        esp_err_t bme688_ret = bme688_read_data(&env_data);
        bme688_ok = (bme688_ret == ESP_OK);
        if (bme688_ok) {
            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "┌─ BME688 (Environmental Sensor) ─────────┐");

            // Check if temperature looks valid
            if (env_data.temperature < -20.0f || env_data.temperature > 60.0f) {
                ESP_LOGW(TAG, "│ ⚠️  Temperature: %7.2f °C (INVALID!)  │", env_data.temperature);
                ESP_LOGW(TAG, "│     Sensor not measuring properly      │");
            } else {
                ESP_LOGI(TAG, "│ Temperature:    %7.2f °C             │", env_data.temperature);
            }

            ESP_LOGI(TAG, "│ Humidity:       %7.2f %%RH            │", env_data.humidity);
            ESP_LOGI(TAG, "│ Pressure:       %7.2f hPa            │", env_data.pressure);

            if (env_data.gas_resistance < 100.0f) {
                ESP_LOGW(TAG, "│ Gas Resistance: %7.0f Ω (LOW/ERROR) │", env_data.gas_resistance);
            } else {
                ESP_LOGI(TAG, "│ Gas Resistance: %7.0f Ω              │", env_data.gas_resistance);
            }

            ESP_LOGI(TAG, "└─────────────────────────────────────────┘");

            // Publish to MQTT
            if (mqtt_is_connected()) {
                mqtt_publish_bme688(&env_data);
            }
        } else {
            ESP_LOGE(TAG, "❌ BME688 sensor read failed: %s", esp_err_to_name(bme688_ret));
            if (bme688_ret == ESP_ERR_INVALID_RESPONSE) {
                ESP_LOGW(TAG, "   Sensor is detected but not taking measurements");
                ESP_LOGW(TAG, "   This may be a faulty BME688 module");
            }
        }

        // Read SCD41 CO2 sensor
        esp_err_t scd41_ret = scd41_read_measurement(&co2_data);
        scd41_ok = (scd41_ret == ESP_OK);
        if (scd41_ok) {
            // Determine CO2 level quality
            const char *co2_level;
            const char *co2_color;
            if (co2_data.co2 <= 400) {
                co2_level = "EXCELLENT (Outdoor level)";
                co2_color = "🟢";
            } else if (co2_data.co2 <= 1000) {
                co2_level = "GOOD";
                co2_color = "🟢";
            } else if (co2_data.co2 <= 1500) {
                co2_level = "MODERATE (Ventilate)";
                co2_color = "🟡";
            } else if (co2_data.co2 <= 2000) {
                co2_level = "POOR (Open windows!)";
                co2_color = "🟠";
            } else if (co2_data.co2 <= 5000) {
                co2_level = "BAD (Drowsiness)";
                co2_color = "🔴";
            } else {
                co2_level = "DANGEROUS";
                co2_color = "🟣";
            }

            ESP_LOGI(TAG, "");
            ESP_LOGI(TAG, "┌─ SCD41 (CO2 Sensor) ────────────────────┐");
            ESP_LOGI(TAG, "│ CO2:         %6d ppm  %s %s", co2_data.co2, co2_color, co2_level);
            ESP_LOGI(TAG, "│ Temperature: %7.2f °C               │", co2_data.temperature);
            ESP_LOGI(TAG, "│ Humidity:    %7.2f %%RH              │", co2_data.humidity);
            ESP_LOGI(TAG, "└─────────────────────────────────────────┘");

            // Publish to MQTT
            if (mqtt_is_connected()) {
                mqtt_publish_scd41(&co2_data);
            }
        } else if (scd41_ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGW(TAG, "⏳ SCD41 data not ready yet (sensor warming up...)");
        } else {
            ESP_LOGE(TAG, "❌ SCD41 sensor read failed: %s", esp_err_to_name(scd41_ret));
        }

        // Summary
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "─────────────────────────────────────────");
        ESP_LOGI(TAG, "Sensor Status:");
        ESP_LOGI(TAG, "  HM3301 (PM2.5):    %s", hm3301_ok ? "✓ OK" : "✗ Failed");

        // Special handling for BME688 with detailed warning
        if (bme688_ok && (env_data.temperature < -20.0f || env_data.temperature > 60.0f)) {
            ESP_LOGW(TAG, "  BME688 (Temp/Hum): ⚠️  FAULTY (Detected but bad readings)");
        } else if (bme688_ret == ESP_ERR_INVALID_RESPONSE) {
            ESP_LOGW(TAG, "  BME688 (Temp/Hum): ⚠️  FAULTY (Not measuring)");
        } else {
            ESP_LOGI(TAG, "  BME688 (Temp/Hum): %s", bme688_ok ? "✓ OK" : "✗ Failed");
        }

        ESP_LOGI(TAG, "  SCD41 (CO2):       %s", scd41_ok ? "✓ OK" : (scd41_ret == ESP_ERR_NOT_FOUND ? "⏳ Warming up" : "✗ Failed"));
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "Connectivity:");
        ESP_LOGI(TAG, "  WiFi: %s", wifi_is_connected() ? "✓ Connected" : "✗ Disconnected");
        ESP_LOGI(TAG, "  MQTT: %s", mqtt_is_connected() ? "✓ Connected" : "✗ Disconnected");
        ESP_LOGI(TAG, "========================================");

        // Publish combined JSON payload
        if (mqtt_is_connected() && (hm3301_ok || bme688_ok || scd41_ok)) {
            mqtt_publish_all_sensors(
                hm3301_ok ? &pm_data : NULL,
                bme688_ok ? &env_data : NULL,
                scd41_ok ? &co2_data : NULL
            );
        }

        // Log sensor data
        data_logger_log_reading(
            hm3301_ok ? &pm_data : NULL,
            bme688_ok ? &env_data : NULL,
            scd41_ok ? &co2_data : NULL
        );

        // Print statistics every 20 readings
        if (iteration % 20 == 0) {
            ESP_LOGI(TAG, "");
            data_logger_print_stats();
        }

        // Export CSV data every 100 readings (or ~8 minutes at 5s intervals)
        if (iteration % 100 == 0) {
            ESP_LOGI(TAG, "");
            data_logger_export_csv();
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_READ_INTERVAL_MS));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  ESP32 Multi-Sensor MQTT Application");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "ESP-IDF Version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, "Chip Model: %s", CONFIG_IDF_TARGET);
    ESP_LOGI(TAG, "Free heap: %ld bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "========================================");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize WiFi
    ESP_LOGI(TAG, "Initializing WiFi...");
    ret = wifi_init_sta();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi initialization failed!");
        // Continue anyway, sensors will work without WiFi
    } else {
        ESP_LOGI(TAG, "WiFi connected! IP: %s", wifi_get_ip());
    }

    // Initialize MQTT (only if WiFi is connected)
    if (wifi_is_connected()) {
        ESP_LOGI(TAG, "Starting MQTT client...");
        ret = mqtt_app_start();
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "MQTT initialization failed, will continue anyway");
        } else {
            ESP_LOGI(TAG, "MQTT client started");
        }

        // Initialize SNTP time synchronization
        ESP_LOGI(TAG, "Starting time synchronization...");
        ret = time_sync_init();
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "Time sync initialization failed");
        } else {
            ESP_LOGI(TAG, "Time sync started");
        }
    }

    // Initialize I2C
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Initializing I2C bus...");
    ret = i2c_master_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed!");
        return;
    }

    // Wait a bit for sensors to power up
    ESP_LOGI(TAG, "Waiting for sensors to power up...");
    vTaskDelay(pdMS_TO_TICKS(500));

    // Scan I2C bus for connected devices
    i2c_scan_bus();

    // Check power and voltage status
    ESP_LOGI(TAG, "");
    power_monitor_check();

    // Initialize HM3301 PM2.5 sensor
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Initializing HM3301 PM2.5 sensor (Address: 0x%02X)...", HM3301_ADDR);
    ret = hm3301_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "⚠️  HM3301 initialization failed: %s", esp_err_to_name(ret));
        ESP_LOGW(TAG, "    Continuing without HM3301 sensor");
    } else {
        ESP_LOGI(TAG, "✓ HM3301 initialized successfully");
    }

    // Initialize BME688 environmental sensor
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Initializing BME688 environmental sensor (Address: 0x%02X or 0x76)...", BME688_ADDR);
    ret = bme688_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "⚠️  BME688 initialization failed: %s", esp_err_to_name(ret));
        ESP_LOGW(TAG, "    Note: BME688 can be at address 0x76 or 0x77");
        ESP_LOGW(TAG, "    Continuing without BME688 sensor");
    } else {
        ESP_LOGI(TAG, "✓ BME688 initialized successfully");
    }

    // Initialize SCD41 CO2 sensor
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Initializing SCD41 CO2 sensor (Address: 0x%02X)...", SCD41_ADDR);
    ret = scd41_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "⚠️  SCD41 initialization failed: %s", esp_err_to_name(ret));
        ESP_LOGW(TAG, "    Continuing without SCD41 sensor");
    } else {
        ESP_LOGI(TAG, "✓ SCD41 initialized successfully");
    }

    // Print sensor status
    vTaskDelay(pdMS_TO_TICKS(100));
    print_sensor_status();

    // Initialize data logger
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "Initializing data logger...");
    ret = data_logger_init();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Data logger initialization failed");
    } else {
        ESP_LOGI(TAG, "✓ Data logger initialized");
    }

    // Create sensor reading task
    xTaskCreate(sensor_task, "sensor_task", 4096, NULL, 5, &sensor_task_handle);

    ESP_LOGI(TAG, "Application started successfully!");
    ESP_LOGI(TAG, "Sensor readings will appear every %d seconds", SENSOR_READ_INTERVAL_MS / 1000);
}
