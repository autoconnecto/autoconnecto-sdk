/**
 * basic_telemetry_mqtt — ESP-IDF template for Autoconnecto
 *
 * Publishes the same telemetry keys as examples/BasicTelemetry_mqtt (Arduino):
 *   temperature, humidity, current, power, voltage1, voltage2, voltage3
 *
 * MQTTS: mqtt.autoconnecto.in:8883
 * Topic: devices/{token}/telemetry
 * Auth:  username = client_id = device token
 *
 * Configure: idf.py menuconfig → Autoconnecto
 * Code review + static only — not board-verified.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

#include "mqtt_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"

#include "sdkconfig.h"

static const char *TAG = "ac_tel";

#define WIFI_CONNECTED_BIT BIT0
static EventGroupHandle_t s_wifi_events;
static esp_mqtt_client_handle_t s_mqtt;

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "Wi-Fi disconnected — retry");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_wifi_events, WIFI_CONNECTED_BIT);
    }
}

static void wifi_init_sta(void)
{
    s_wifi_events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, CONFIG_AC_WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strncpy((char *)wifi_config.sta.password, CONFIG_AC_WIFI_PASSWORD, sizeof(wifi_config.sta.password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    xEventGroupWaitBits(s_wifi_events, WIFI_CONNECTED_BIT, false, true, portMAX_DELAY);
    ESP_LOGI(TAG, "Wi-Fi connected");
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    esp_mqtt_event_handle_t event = data;
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected");
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT error");
        break;
    default:
        break;
    }
    (void)event;
}

static void mqtt_start(void)
{
    const char *token = CONFIG_AC_DEVICE_TOKEN;
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_AC_MQTT_URI,
        .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,
        .credentials.username = token,
        .credentials.client_id = token,
        /* password unused */
    };
    s_mqtt = esp_mqtt_client_init(&mqtt_cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL));
    ESP_ERROR_CHECK(esp_mqtt_client_start(s_mqtt));
}

static void publish_telemetry(void)
{
    char topic[192];
    snprintf(topic, sizeof(topic), "devices/%s/telemetry", CONFIG_AC_DEVICE_TOKEN);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "temperature", 20 + (esp_random() % 15));
    cJSON_AddNumberToObject(root, "humidity", 40 + (esp_random() % 40));
    cJSON_AddNumberToObject(root, "current", 1 + (esp_random() % 9));
    cJSON_AddNumberToObject(root, "power", 100 + (esp_random() % 400));
    cJSON_AddNumberToObject(root, "voltage1", 220 + (esp_random() % 60));
    cJSON_AddNumberToObject(root, "voltage2", 220 + (esp_random() % 60));
    cJSON_AddNumberToObject(root, "voltage3", 220 + (esp_random() % 60));
    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!payload) {
        return;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt, topic, payload, 0, 1, 0);
    ESP_LOGI(TAG, "telemetry msg_id=%d %s", msg_id, payload);
    free(payload);
}

static void telemetry_task(void *arg)
{
    (void)arg;
    while (1) {
        publish_telemetry();
        vTaskDelay(pdMS_TO_TICKS(CONFIG_AC_TELEMETRY_INTERVAL_MS));
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    wifi_init_sta();
    mqtt_start();
    xTaskCreate(telemetry_task, "tel", 4096, NULL, 5, NULL);
}
