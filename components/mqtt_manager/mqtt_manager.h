#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include "esp_err.h"
#include "hm3301.h"
#include "bme688.h"
#include "scd41.h"

// MQTT Broker Configuration - Change to your Raspberry Pi IP
#define MQTT_BROKER_URI     "mqtt://192.168.1.100:1883"  // Change to your RPi IP
#define MQTT_USERNAME       ""  // Optional: set if your broker needs auth
#define MQTT_PASSWORD       ""  // Optional: set if your broker needs auth

// Device ID - Change to unique identifier for this device
#define DEVICE_ID           "esp32_sensor_01"

// MQTT Topics
#define MQTT_TOPIC_BASE     "home/sensors/" DEVICE_ID

// Individual sensor topics
#define TOPIC_HM3301_PM10       MQTT_TOPIC_BASE "/hm3301/pm1_0"
#define TOPIC_HM3301_PM25       MQTT_TOPIC_BASE "/hm3301/pm2_5"
#define TOPIC_HM3301_PM100      MQTT_TOPIC_BASE "/hm3301/pm10"

#define TOPIC_BME688_TEMP       MQTT_TOPIC_BASE "/bme688/temperature"
#define TOPIC_BME688_HUMID      MQTT_TOPIC_BASE "/bme688/humidity"
#define TOPIC_BME688_PRESS      MQTT_TOPIC_BASE "/bme688/pressure"
#define TOPIC_BME688_GAS        MQTT_TOPIC_BASE "/bme688/gas_resistance"

#define TOPIC_SCD41_CO2         MQTT_TOPIC_BASE "/scd41/co2"
#define TOPIC_SCD41_TEMP        MQTT_TOPIC_BASE "/scd41/temperature"
#define TOPIC_SCD41_HUMID       MQTT_TOPIC_BASE "/scd41/humidity"

// Status topics
#define TOPIC_STATUS            MQTT_TOPIC_BASE "/status"
#define TOPIC_UPTIME            MQTT_TOPIC_BASE "/uptime"

/**
 * @brief Initialize and connect to MQTT broker
 * @return ESP_OK on success
 */
esp_err_t mqtt_app_start(void);

/**
 * @brief Check if MQTT is connected
 * @return true if connected, false otherwise
 */
bool mqtt_is_connected(void);

/**
 * @brief Publish HM3301 sensor data
 * @param data Pointer to HM3301 data structure
 * @return ESP_OK on success
 */
esp_err_t mqtt_publish_hm3301(const hm3301_data_t *data);

/**
 * @brief Publish BME688 sensor data
 * @param data Pointer to BME688 data structure
 * @return ESP_OK on success
 */
esp_err_t mqtt_publish_bme688(const bme688_data_t *data);

/**
 * @brief Publish SCD41 sensor data
 * @param data Pointer to SCD41 data structure
 * @return ESP_OK on success
 */
esp_err_t mqtt_publish_scd41(const scd41_data_t *data);

/**
 * @brief Publish device status
 * @param status Status string (e.g., "online", "offline")
 * @return ESP_OK on success
 */
esp_err_t mqtt_publish_status(const char *status);

/**
 * @brief Publish all sensor data at once (JSON format)
 * @param pm_data HM3301 data
 * @param env_data BME688 data
 * @param co2_data SCD41 data
 * @return ESP_OK on success
 */
esp_err_t mqtt_publish_all_sensors(const hm3301_data_t *pm_data,
                                   const bme688_data_t *env_data,
                                   const scd41_data_t *co2_data);

#endif // MQTT_MANAGER_H
