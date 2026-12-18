/**
 * attributes_health_mqtt — ESP-IDF template for Autoconnecto
 *
 * Publishes optional diagnostics as CLIENT attributes (same keys as Arduino
 * BasicTelemetry_mqtt health block / DIAGNOSTICS.md):
 *   wifiRSSI, freeHeap, uptime, sdkVersion
 *
 * Topic: devices/{token}/attributes/client
 * Platform Overview shows these when present — it does not invent values.
 *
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

static const char *TAG = "ac_attr";

#define WIFI_CONNECTED_BIT BIT0
static EventGroupHandle_t s_wifi_events;
static esp_mqtt_client_handle_t s_mqtt;

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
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
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if ((esp_mqtt_event_id_t)id == MQTT_EVENT_CONNECTED) {
        ESP_LOGI(TAG, "MQTT connected");
    }
}

static void mqtt_start(void)
{
    const char *token = CONFIG_AC_DEVICE_TOKEN;
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_AC_MQTT_URI,
        .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,
        .credentials.username = token,
        .credentials.client_id = token,
    };
    s_mqtt = esp_mqtt_client_init(&mqtt_cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(s_mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL));
    ESP_ERROR_CHECK(esp_mqtt_client_start(s_mqtt));
}

static void publish_health(void)
{
    char topic[192];
    snprintf(topic, sizeof(topic), "devices/%s/attributes/client", CONFIG_AC_DEVICE_TOKEN);

    wifi_ap_record_t ap = {0};
    int rssi = -127;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        rssi = ap.rssi;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "wifiRSSI", rssi);
    cJSON_AddNumberToObject(root, "freeHeap", (double)esp_get_free_heap_size());
    cJSON_AddNumberToObject(root, "uptime", (double)(xTaskGetTickCount() * portTICK_PERIOD_MS / 1000));
    cJSON_AddStringToObject(root, "sdkVersion", "esp-idf-example");
    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!payload) {
        return;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt, topic, payload, 0, 1, 0);
    ESP_LOGI(TAG, "attrs msg_id=%d %s", msg_id, payload);
    free(payload);
}

static void attr_task(void *arg)
{
    (void)arg;
    while (1) {
        publish_health();
        vTaskDelay(pdMS_TO_TICKS(CONFIG_AC_ATTR_INTERVAL_MS));
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    wifi_init_sta();
    mqtt_start();
    xTaskCreate(attr_task, "attr", 4096, NULL, 5, NULL);
}
