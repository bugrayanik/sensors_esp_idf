#include "bme688.h"
#include "i2c_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>

static const char *TAG = "BME688";

// Active I2C address (will be detected during init)
static uint8_t bme688_i2c_addr = BME688_ADDR;

// BME688 Registers
#define BME688_REG_CHIP_ID      0xD0
#define BME688_REG_RESET        0xE0
#define BME688_REG_CTRL_HUM     0x72
#define BME688_REG_CTRL_MEAS    0x74
#define BME688_REG_CONFIG       0x75
#define BME688_REG_CTRL_GAS_1   0x71
#define BME688_REG_CTRL_GAS_0   0x70
#define BME688_REG_GAS_WAIT_0   0x64
#define BME688_REG_RES_HEAT_0   0x5A
#define BME688_REG_IDAC_HEAT_0  0x50
#define BME688_REG_MEAS_STATUS  0x1D
#define BME688_REG_PRESS_MSB    0x1F
#define BME688_REG_TEMP_MSB     0x22
#define BME688_REG_HUM_MSB      0x25
#define BME688_REG_GAS_R_MSB    0x2A

#define BME688_CHIP_ID          0x61
#define BME688_SOFT_RESET       0xB6

// Calibration registers
#define BME688_COEFF_ADDR1      0x8A
#define BME688_COEFF_ADDR2      0xE1

// Calibration coefficients
static struct {
    uint16_t par_t1;
    int16_t par_t2;
    int8_t par_t3;
    uint16_t par_p1;
    int16_t par_p2;
    int8_t par_p3;
    int16_t par_p4;
    int16_t par_p5;
    int8_t par_p6;
    int8_t par_p7;
    int16_t par_p8;
    int16_t par_p9;
    uint8_t par_p10;
    uint16_t par_h1;
    uint16_t par_h2;
    int8_t par_h3;
    int8_t par_h4;
    int8_t par_h5;
    uint8_t par_h6;
    int8_t par_h7;
    int8_t par_gh1;
    int16_t par_gh2;
    int8_t par_gh3;
    float t_fine;
} calib_data;

static esp_err_t bme688_read_register(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_write_read_device(I2C_MASTER_NUM, bme688_i2c_addr,
                                 &reg_addr, 1, data, len);
}

static esp_err_t bme688_write_register(uint8_t reg_addr, uint8_t value)
{
    uint8_t data[2] = {reg_addr, value};
    return i2c_write_to_device(I2C_MASTER_NUM, bme688_i2c_addr, data, 2);
}

static esp_err_t bme688_read_calibration_data(void)
{
    uint8_t coeff_array[42];
    esp_err_t ret;

    // Read calibration data from both regions
    ret = bme688_read_register(BME688_COEFF_ADDR1, coeff_array, 25);
    if (ret != ESP_OK) return ret;

    ret = bme688_read_register(BME688_COEFF_ADDR2, &coeff_array[25], 17);
    if (ret != ESP_OK) return ret;

    // Parse calibration coefficients (BME688 datasheet register mapping)
    // par_t1 is at 0xE1:0xE2 (LSB:MSB) = coeff_array[25:26]
    // par_t2 is at 0x8A:0x8B (LSB:MSB) = coeff_array[0:1]
    // par_t3 is at 0x8C = coeff_array[2]
    calib_data.par_t1 = (uint16_t)(coeff_array[26] << 8 | coeff_array[25]);
    calib_data.par_t2 = (int16_t)(coeff_array[1] << 8 | coeff_array[0]);
    calib_data.par_t3 = (int8_t)coeff_array[2];

    ESP_LOGI(TAG, "Temperature calibration: par_t1=%u, par_t2=%d, par_t3=%d",
             calib_data.par_t1, calib_data.par_t2, calib_data.par_t3);

    calib_data.par_p1 = (uint16_t)(coeff_array[5] << 8 | coeff_array[4]);
    calib_data.par_p2 = (int16_t)(coeff_array[7] << 8 | coeff_array[6]);
    calib_data.par_p3 = (int8_t)coeff_array[8];
    calib_data.par_p4 = (int16_t)(coeff_array[11] << 8 | coeff_array[10]);
    calib_data.par_p5 = (int16_t)(coeff_array[13] << 8 | coeff_array[12]);
    calib_data.par_p6 = (int8_t)coeff_array[15];
    calib_data.par_p7 = (int8_t)coeff_array[14];
    calib_data.par_p8 = (int16_t)(coeff_array[19] << 8 | coeff_array[18]);
    calib_data.par_p9 = (int16_t)(coeff_array[21] << 8 | coeff_array[20]);
    calib_data.par_p10 = (uint8_t)coeff_array[22];

    calib_data.par_h1 = (uint16_t)((coeff_array[25] << 4) | (coeff_array[24] & 0x0F));
    calib_data.par_h2 = (uint16_t)((coeff_array[23] << 4) | (coeff_array[24] >> 4));
    calib_data.par_h3 = (int8_t)coeff_array[26];
    calib_data.par_h4 = (int8_t)coeff_array[27];
    calib_data.par_h5 = (int8_t)coeff_array[28];
    calib_data.par_h6 = (uint8_t)coeff_array[29];
    calib_data.par_h7 = (int8_t)coeff_array[30];

    calib_data.par_gh1 = (int8_t)coeff_array[35];
    calib_data.par_gh2 = (int16_t)(coeff_array[34] << 8 | coeff_array[33]);
    calib_data.par_gh3 = (int8_t)coeff_array[36];

    return ESP_OK;
}

esp_err_t bme688_init(void)
{
    ESP_LOGI(TAG, "Initializing BME688 sensor...");
    esp_err_t ret;
    uint8_t chip_id;

    // Try primary address first (0x77)
    bme688_i2c_addr = BME688_ADDR;
    ret = bme688_read_register(BME688_REG_CHIP_ID, &chip_id, 1);

    if (ret != ESP_OK || chip_id != BME688_CHIP_ID) {
        // Try alternative address (0x76)
        ESP_LOGW(TAG, "Not found at 0x%02X, trying alternative address 0x%02X...",
                 BME688_ADDR, BME688_ADDR_ALT);
        bme688_i2c_addr = BME688_ADDR_ALT;
        ret = bme688_read_register(BME688_REG_CHIP_ID, &chip_id, 1);

        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to read chip ID at both addresses: %s", esp_err_to_name(ret));
            return ret;
        }

        if (chip_id != BME688_CHIP_ID) {
            ESP_LOGE(TAG, "Invalid chip ID: 0x%02X (expected 0x%02X)", chip_id, BME688_CHIP_ID);
            return ESP_ERR_NOT_FOUND;
        }
    }

    ESP_LOGI(TAG, "BME688 found at address 0x%02X", bme688_i2c_addr);
    ESP_LOGI(TAG, "BME688 chip ID verified: 0x%02X", chip_id);

    // Soft reset
    ret = bme688_write_register(BME688_REG_RESET, BME688_SOFT_RESET);
    if (ret != ESP_OK) return ret;
    vTaskDelay(pdMS_TO_TICKS(50));  // Increased delay for reset

    // Read calibration data
    ret = bme688_read_calibration_data();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read calibration data");
        return ret;
    }

    // Configure humidity oversampling (x2)
    ret = bme688_write_register(BME688_REG_CTRL_HUM, 0x02);
    if (ret != ESP_OK) return ret;

    // DISABLE gas heater to prevent self-heating
    // Gas measurement requires BSEC 2.0 library anyway
    // For now, only use BME688 for temp/humidity/pressure
    ret = bme688_write_register(BME688_REG_CTRL_GAS_1, 0x00);  // run_gas disabled
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to disable gas heater");
    }

    // Configure temperature and pressure oversampling (x2), forced mode
    // Mode bits: 00 = sleep, 01 = forced, 11 = normal
    // We use forced mode to ensure fresh measurements
    ret = bme688_write_register(BME688_REG_CTRL_MEAS, 0x49);  // 010 010 01 = forced mode
    if (ret != ESP_OK) return ret;

    vTaskDelay(pdMS_TO_TICKS(100));  // Wait for first measurement

    ESP_LOGI(TAG, "BME688 initialized successfully (gas heater disabled to prevent self-heating)");
    return ESP_OK;
}

bool bme688_is_ready(void)
{
    uint8_t chip_id;
    esp_err_t ret = bme688_read_register(BME688_REG_CHIP_ID, &chip_id, 1);
    return (ret == ESP_OK && chip_id == BME688_CHIP_ID);
}

static float compensate_temperature(uint32_t temp_adc)
{
    float var1, var2, calc_temp;

    var1 = ((((float)temp_adc / 16384.0f) - ((float)calib_data.par_t1 / 1024.0f)) *
            (float)calib_data.par_t2);
    var2 = (((((float)temp_adc / 131072.0f) - ((float)calib_data.par_t1 / 8192.0f)) *
             (((float)temp_adc / 131072.0f) - ((float)calib_data.par_t1 / 8192.0f))) *
            ((float)calib_data.par_t3 * 16.0f));

    calib_data.t_fine = var1 + var2;
    calc_temp = calib_data.t_fine / 5120.0f;

    return calc_temp;
}

static float compensate_pressure(uint32_t pres_adc)
{
    float var1, var2, var3, calc_pres;

    var1 = (calib_data.t_fine / 2.0f) - 64000.0f;
    var2 = var1 * var1 * ((float)calib_data.par_p6 / 131072.0f);
    var2 = var2 + (var1 * (float)calib_data.par_p5 * 2.0f);
    var2 = (var2 / 4.0f) + ((float)calib_data.par_p4 * 65536.0f);
    var1 = ((((float)calib_data.par_p3 * var1 * var1) / 16384.0f) +
            ((float)calib_data.par_p2 * var1)) / 524288.0f;
    var1 = (1.0f + (var1 / 32768.0f)) * (float)calib_data.par_p1;
    calc_pres = 1048576.0f - (float)pres_adc;

    if ((int)var1 != 0) {
        calc_pres = ((calc_pres - (var2 / 4096.0f)) * 6250.0f) / var1;
        var1 = ((float)calib_data.par_p9 * calc_pres * calc_pres) / 2147483648.0f;
        var2 = calc_pres * ((float)calib_data.par_p8 / 32768.0f);
        var3 = (calc_pres / 256.0f) * (calc_pres / 256.0f) * (calc_pres / 256.0f) *
               (calib_data.par_p10 / 131072.0f);
        calc_pres = calc_pres + (var1 + var2 + var3 + ((float)calib_data.par_p7 * 128.0f)) / 16.0f;
    } else {
        calc_pres = 0;
    }

    return calc_pres / 100.0f;  // Convert to hPa
}

static float compensate_humidity(uint32_t hum_adc)
{
    float calc_hum, var1, var2, var3, var4;
    float temp_comp = calib_data.t_fine / 5120.0f;

    var1 = (float)hum_adc - (((float)calib_data.par_h1 * 16.0f) +
           (((float)calib_data.par_h3 / 2.0f) * temp_comp));
    var2 = var1 * ((float)calib_data.par_h2 / 262144.0f *
           (1.0f + (((float)calib_data.par_h4 / 16384.0f) * temp_comp) +
           (((float)calib_data.par_h5 / 1048576.0f) * temp_comp * temp_comp)));
    var3 = (float)calib_data.par_h6 / 16384.0f;
    var4 = (float)calib_data.par_h7 / 2097152.0f;
    calc_hum = var2 + ((var3 + (var4 * temp_comp)) * var2 * var2);

    if (calc_hum > 100.0f) calc_hum = 100.0f;
    else if (calc_hum < 0.0f) calc_hum = 0.0f;

    return calc_hum;
}

esp_err_t bme688_read_data(bme688_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;

    // Trigger forced mode measurement
    // In forced mode, sensor goes to sleep after measurement
    // We need to trigger it again for each reading
    ret = bme688_write_register(BME688_REG_CTRL_MEAS, 0x49);  // Trigger forced mode
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to trigger measurement");
        return ret;
    }

    // Wait for measurement to complete by polling MEAS_STATUS register
    // Bit 5 = measuring (1 = in progress, 0 = complete)
    uint8_t meas_status;
    int timeout = 0;
    do {
        vTaskDelay(pdMS_TO_TICKS(10));
        ret = bme688_read_register(BME688_REG_MEAS_STATUS, &meas_status, 1);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to read measurement status");
            return ret;
        }
        timeout++;
        if (timeout > 50) {  // 500ms timeout
            ESP_LOGE(TAG, "Measurement timeout! Status: 0x%02X", meas_status);
            return ESP_ERR_TIMEOUT;
        }
    } while (meas_status & 0x20);  // Wait while measuring bit is set

    ESP_LOGI(TAG, "Measurement complete after %d polls, status: 0x%02X", timeout, meas_status);

    uint8_t buffer[8];

    // Read pressure data
    ret = bme688_read_register(BME688_REG_PRESS_MSB, buffer, 3);
    if (ret != ESP_OK) return ret;
    uint32_t pres_adc = (uint32_t)((buffer[0] << 12) | (buffer[1] << 4) | (buffer[2] >> 4));

    // Read temperature data
    ret = bme688_read_register(BME688_REG_TEMP_MSB, buffer, 3);
    if (ret != ESP_OK) return ret;
    uint32_t temp_adc = (uint32_t)((buffer[0] << 12) | (buffer[1] << 4) | (buffer[2] >> 4));

    // Read humidity data
    ret = bme688_read_register(BME688_REG_HUM_MSB, buffer, 2);
    if (ret != ESP_OK) return ret;
    uint32_t hum_adc = (uint32_t)((buffer[0] << 8) | buffer[1]);

    ESP_LOGI(TAG, "Raw ADC values - Temp: 0x%06lX, Press: 0x%06lX, Hum: 0x%04lX",
             temp_adc, pres_adc, hum_adc);

    // Check if readings are valid (not stuck at reset values)
    if (temp_adc == 0x80000 || temp_adc == 0) {
        ESP_LOGE(TAG, "Invalid temperature ADC value: 0x%06lX (sensor not measuring)", temp_adc);
        return ESP_ERR_INVALID_RESPONSE;
    }

    // Read gas resistance data
    ret = bme688_read_register(BME688_REG_GAS_R_MSB, buffer, 2);
    if (ret != ESP_OK) return ret;
    uint16_t gas_adc = (uint16_t)((buffer[0] << 2) | (buffer[1] >> 6));
    uint8_t gas_range = buffer[1] & 0x0F;

    // Compensate values
    data->temperature = compensate_temperature(temp_adc);
    data->pressure = compensate_pressure(pres_adc);
    data->humidity = compensate_humidity(hum_adc);

    // Calculate gas resistance (simplified)
    const float range_sw_err = 0.0f;
    float var1 = (1340.0f + (5.0f * range_sw_err)) * (1 << gas_range);
    data->gas_resistance = var1 * gas_adc;

    ESP_LOGI(TAG, "Compensated: Temp: %.2f°C, Hum: %.2f%%, Press: %.2fhPa, Gas: %.0fΩ",
             data->temperature, data->humidity, data->pressure, data->gas_resistance);

    return ESP_OK;
}
