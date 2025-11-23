#include <mqtt_client.h>  // ESP-IDF MQTT component
#include "mqtt_manager.h"  // Local header
#include "esp_log.h"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "MQTT";
static esp_mqtt_client_handle_t mqtt_client = NULL;
static bool mqtt_connected = false;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        mqtt_connected = true;

        // Publish online status
        mqtt_publish_status("online");
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        mqtt_connected = false;
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_PUBLISHED:
        ESP_LOGD(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        ESP_LOGI(TAG, "TOPIC=%.*s", event->topic_len, event->topic);
        ESP_LOGI(TAG, "DATA=%.*s", event->data_len, event->data);
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
        break;

    default:
        ESP_LOGD(TAG, "Other event id:%d", event->event_id);
        break;
    }
}

esp_err_t mqtt_app_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    // Add credentials if configured
    if (strlen(MQTT_USERNAME) > 0) {
        mqtt_cfg.credentials.username = MQTT_USERNAME;
    }
    if (strlen(MQTT_PASSWORD) > 0) {
        mqtt_cfg.credentials.authentication.password = MQTT_PASSWORD;
    }

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return ESP_FAIL;
    }

    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_err_t ret = esp_mqtt_client_start(mqtt_client);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "MQTT client started successfully");
    } else {
        ESP_LOGE(TAG, "Failed to start MQTT client");
    }

    return ret;
}

bool mqtt_is_connected(void)
{
    return mqtt_connected;
}

esp_err_t mqtt_publish_hm3301(const hm3301_data_t *data)
{
    if (!mqtt_connected || data == NULL) {
        return ESP_FAIL;
    }

    char payload[32];

    // Publish PM1.0
    snprintf(payload, sizeof(payload), "%d", data->pm1_0_atm);
    esp_mqtt_client_publish(mqtt_client, TOPIC_HM3301_PM10, payload, 0, 1, 0);

    // Publish PM2.5
    snprintf(payload, sizeof(payload), "%d", data->pm2_5_atm);
    esp_mqtt_client_publish(mqtt_client, TOPIC_HM3301_PM25, payload, 0, 1, 0);

    // Publish PM10
    snprintf(payload, sizeof(payload), "%d", data->pm10_atm);
    esp_mqtt_client_publish(mqtt_client, TOPIC_HM3301_PM100, payload, 0, 1, 0);

    ESP_LOGD(TAG, "Published HM3301 data");
    return ESP_OK;
}

esp_err_t mqtt_publish_bme688(const bme688_data_t *data)
{
    if (!mqtt_connected || data == NULL) {
        return ESP_FAIL;
    }

    char payload[32];

    // Publish Temperature
    snprintf(payload, sizeof(payload), "%.2f", data->temperature);
    esp_mqtt_client_publish(mqtt_client, TOPIC_BME688_TEMP, payload, 0, 1, 0);

    // Publish Humidity
    snprintf(payload, sizeof(payload), "%.2f", data->humidity);
    esp_mqtt_client_publish(mqtt_client, TOPIC_BME688_HUMID, payload, 0, 1, 0);

    // Publish Pressure
    snprintf(payload, sizeof(payload), "%.2f", data->pressure);
    esp_mqtt_client_publish(mqtt_client, TOPIC_BME688_PRESS, payload, 0, 1, 0);

    // Publish Gas Resistance
    snprintf(payload, sizeof(payload), "%.0f", data->gas_resistance);
    esp_mqtt_client_publish(mqtt_client, TOPIC_BME688_GAS, payload, 0, 1, 0);

    ESP_LOGD(TAG, "Published BME688 data");
    return ESP_OK;
}

esp_err_t mqtt_publish_scd41(const scd41_data_t *data)
{
    if (!mqtt_connected || data == NULL) {
        return ESP_FAIL;
    }

    char payload[32];

    // Publish CO2
    snprintf(payload, sizeof(payload), "%d", data->co2);
    esp_mqtt_client_publish(mqtt_client, TOPIC_SCD41_CO2, payload, 0, 1, 0);

    // Publish Temperature
    snprintf(payload, sizeof(payload), "%.2f", data->temperature);
    esp_mqtt_client_publish(mqtt_client, TOPIC_SCD41_TEMP, payload, 0, 1, 0);

    // Publish Humidity
    snprintf(payload, sizeof(payload), "%.2f", data->humidity);
    esp_mqtt_client_publish(mqtt_client, TOPIC_SCD41_HUMID, payload, 0, 1, 0);

    ESP_LOGD(TAG, "Published SCD41 data");
    return ESP_OK;
}

esp_err_t mqtt_publish_status(const char *status)
{
    if (!mqtt_connected || status == NULL) {
        return ESP_FAIL;
    }

    esp_mqtt_client_publish(mqtt_client, TOPIC_STATUS, status, 0, 1, 1);
    ESP_LOGI(TAG, "Published status: %s", status);
    return ESP_OK;
}

esp_err_t mqtt_publish_all_sensors(const hm3301_data_t *pm_data,
                                   const bme688_data_t *env_data,
                                   const scd41_data_t *co2_data)
{
    if (!mqtt_connected) {
        return ESP_FAIL;
    }

    // Create JSON payload with all sensor data
    char json[512];
    snprintf(json, sizeof(json),
        "{"
        "\"device_id\":\"%s\","
        "\"hm3301\":{\"pm1_0\":%d,\"pm2_5\":%d,\"pm10\":%d},"
        "\"bme688\":{\"temperature\":%.2f,\"humidity\":%.2f,\"pressure\":%.2f,\"gas_resistance\":%.0f},"
        "\"scd41\":{\"co2\":%d,\"temperature\":%.2f,\"humidity\":%.2f}"
        "}",
        DEVICE_ID,
        pm_data ? pm_data->pm1_0_atm : 0,
        pm_data ? pm_data->pm2_5_atm : 0,
        pm_data ? pm_data->pm10_atm : 0,
        env_data ? env_data->temperature : 0.0,
        env_data ? env_data->humidity : 0.0,
        env_data ? env_data->pressure : 0.0,
        env_data ? env_data->gas_resistance : 0.0,
        co2_data ? co2_data->co2 : 0,
        co2_data ? co2_data->temperature : 0.0,
        co2_data ? co2_data->humidity : 0.0
    );

    // Publish to combined topic
    char topic[128];
    snprintf(topic, sizeof(topic), "%s/all", MQTT_TOPIC_BASE);
    esp_mqtt_client_publish(mqtt_client, topic, json, 0, 1, 0);

    ESP_LOGD(TAG, "Published all sensor data as JSON");
    return ESP_OK;
}
