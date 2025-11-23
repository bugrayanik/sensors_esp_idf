#include "data_logger.h"
#include "esp_log.h"
#include "esp_system.h"
#include <time.h>
#include <sys/time.h>
#include <string.h>

static const char *TAG = "DATA_LOGGER";

// In-memory data storage (last 100 readings)
#define MAX_LOG_ENTRIES 100

typedef struct {
    time_t timestamp;
    uint16_t pm1_0;
    uint16_t pm2_5;
    uint16_t pm10;
    float temperature;
    float humidity;
    float pressure;
    uint16_t co2;
    bool pm_valid;
    bool env_valid;
    bool co2_valid;
} log_entry_t;

static log_entry_t log_buffer[MAX_LOG_ENTRIES];
static int log_count = 0;
static int log_index = 0;

// Statistics
typedef struct {
    uint16_t pm2_5_min;
    uint16_t pm2_5_max;
    uint32_t pm2_5_sum;
    uint16_t co2_min;
    uint16_t co2_max;
    uint32_t co2_sum;
    float temp_min;
    float temp_max;
    float temp_sum;
    int valid_count;
} stats_t;

static stats_t stats = {
    .pm2_5_min = 9999,
    .pm2_5_max = 0,
    .pm2_5_sum = 0,
    .co2_min = 9999,
    .co2_max = 0,
    .co2_sum = 0,
    .temp_min = 999.0f,
    .temp_max = -999.0f,
    .temp_sum = 0.0f,
    .valid_count = 0
};

esp_err_t data_logger_init(void)
{
    ESP_LOGI(TAG, "Data logger initialized (in-memory buffer: %d entries)", MAX_LOG_ENTRIES);
    memset(log_buffer, 0, sizeof(log_buffer));
    log_count = 0;
    log_index = 0;
    return ESP_OK;
}

void data_logger_log_reading(const hm3301_data_t *pm_data,
                              const bme688_data_t *env_data,
                              const scd41_data_t *co2_data)
{
    log_entry_t *entry = &log_buffer[log_index];

    // Get current time
    time_t now;
    time(&now);
    entry->timestamp = now;

    // Store PM data
    if (pm_data) {
        entry->pm1_0 = pm_data->pm1_0_atm;
        entry->pm2_5 = pm_data->pm2_5_atm;
        entry->pm10 = pm_data->pm10_atm;
        entry->pm_valid = true;

        // Update statistics
        if (entry->pm2_5 < stats.pm2_5_min) stats.pm2_5_min = entry->pm2_5;
        if (entry->pm2_5 > stats.pm2_5_max) stats.pm2_5_max = entry->pm2_5;
        stats.pm2_5_sum += entry->pm2_5;
    } else {
        entry->pm_valid = false;
    }

    // Store environmental data
    if (env_data) {
        entry->temperature = env_data->temperature;
        entry->humidity = env_data->humidity;
        entry->pressure = env_data->pressure;
        entry->env_valid = true;
    } else {
        entry->env_valid = false;
    }

    // Store CO2 data
    if (co2_data) {
        entry->co2 = co2_data->co2;
        entry->co2_valid = true;

        // Use SCD41 temperature for statistics (more reliable)
        if (co2_data->temperature < stats.temp_min) stats.temp_min = co2_data->temperature;
        if (co2_data->temperature > stats.temp_max) stats.temp_max = co2_data->temperature;
        stats.temp_sum += co2_data->temperature;

        if (entry->co2 < stats.co2_min) stats.co2_min = entry->co2;
        if (entry->co2 > stats.co2_max) stats.co2_max = entry->co2;
        stats.co2_sum += entry->co2;

        stats.valid_count++;
    } else {
        entry->co2_valid = false;
    }

    // Move to next entry (circular buffer)
    log_index = (log_index + 1) % MAX_LOG_ENTRIES;
    if (log_count < MAX_LOG_ENTRIES) {
        log_count++;
    }
}

void data_logger_print_stats(void)
{
    if (stats.valid_count == 0) {
        ESP_LOGW(TAG, "No data logged yet");
        return;
    }

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  DATA LOGGER STATISTICS");
    ESP_LOGI(TAG, "  (Based on %d readings)", stats.valid_count);
    ESP_LOGI(TAG, "========================================");

    if (stats.pm2_5_max > 0) {
        uint16_t pm2_5_avg = stats.pm2_5_sum / stats.valid_count;
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "PM2.5 Air Quality:");
        ESP_LOGI(TAG, "  Min: %d μg/m³", stats.pm2_5_min);
        ESP_LOGI(TAG, "  Max: %d μg/m³", stats.pm2_5_max);
        ESP_LOGI(TAG, "  Avg: %d μg/m³", pm2_5_avg);

        // Trend analysis
        if (pm2_5_avg > 55) {
            ESP_LOGW(TAG, "  ⚠️  Average is UNHEALTHY - take action!");
        } else if (pm2_5_avg > 35) {
            ESP_LOGW(TAG, "  ⚠️  Average is MODERATE - could be better");
        } else if (pm2_5_avg <= 12) {
            ESP_LOGI(TAG, "  ✓ Average is GOOD!");
        }
    }

    if (stats.co2_max > 0) {
        uint16_t co2_avg = stats.co2_sum / stats.valid_count;
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "CO2 Levels:");
        ESP_LOGI(TAG, "  Min: %d ppm", stats.co2_min);
        ESP_LOGI(TAG, "  Max: %d ppm", stats.co2_max);
        ESP_LOGI(TAG, "  Avg: %d ppm", co2_avg);

        if (co2_avg > 1000) {
            ESP_LOGW(TAG, "  ⚠️  Average is HIGH - improve ventilation");
        } else {
            ESP_LOGI(TAG, "  ✓ Average is GOOD!");
        }
    }

    if (stats.temp_max > -999.0f) {
        float temp_avg = stats.temp_sum / stats.valid_count;
        ESP_LOGI(TAG, "");
        ESP_LOGI(TAG, "Temperature:");
        ESP_LOGI(TAG, "  Min: %.2f °C", stats.temp_min);
        ESP_LOGI(TAG, "  Max: %.2f °C", stats.temp_max);
        ESP_LOGI(TAG, "  Avg: %.2f °C", temp_avg);
    }

    ESP_LOGI(TAG, "========================================");
}

void data_logger_export_csv(void)
{
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "CSV DATA EXPORT (Copy & Paste)");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "");

    // CSV Header
    printf("Timestamp,PM1.0,PM2.5,PM10,CO2,Temperature,Humidity,Pressure\n");

    // Export all logged entries
    int start_idx = log_count < MAX_LOG_ENTRIES ? 0 : log_index;
    for (int i = 0; i < log_count; i++) {
        int idx = (start_idx + i) % MAX_LOG_ENTRIES;
        log_entry_t *entry = &log_buffer[idx];

        char time_str[64];
        struct tm timeinfo;
        localtime_r(&entry->timestamp, &timeinfo);
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &timeinfo);

        printf("%s,", time_str);

        if (entry->pm_valid) {
            printf("%d,%d,%d,", entry->pm1_0, entry->pm2_5, entry->pm10);
        } else {
            printf(",,,");
        }

        if (entry->co2_valid) {
            printf("%d,", entry->co2);
        } else {
            printf(",");
        }

        if (entry->env_valid) {
            printf("%.2f,%.2f,%.2f\n",
                   entry->temperature, entry->humidity, entry->pressure);
        } else {
            printf(",,\n");
        }
    }

    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "Copy the above data to:");
    ESP_LOGI(TAG, "  - Excel / Google Sheets");
    ESP_LOGI(TAG, "  - Online graphing tools");
    ESP_LOGI(TAG, "  - Air quality tracking websites");
    ESP_LOGI(TAG, "========================================");
}
