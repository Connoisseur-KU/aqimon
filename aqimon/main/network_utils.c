#include "network_utils.h"

#ifdef DEBUG_NETW
static const char *TAG = "NETWORK_LOG";
#endif


/* FreeRTOS event group to signal when we are connected*/
static EventGroupHandle_t s_wifi_event_group;
static esp_mqtt_client_handle_t mqtt_aqimon = NULL;


static int s_retry_num = 0;
volatile uint8_t is_connected = 0;


/** Handle Wi-Fi lifecycle and IP-acquisition events. */
static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data);


/** Process MQTT connection and disconnection events. */
static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t event); 


/** Adapt ESP-IDF MQTT events to the AQIMON MQTT callback. */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data); 


static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (s_retry_num < WIFI_MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
#ifdef DEBUG_NETW
            ESP_LOGI(TAG, "retry to connect to the AP");
#endif
        } else {
            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
#ifdef DEBUG_NETW
        ESP_LOGI(TAG,"connect to the AP fail");
#endif
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
#ifdef DEBUG_NETW
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:%s",
                 ip4addr_ntoa(&event->ip_info.ip));
#endif
        s_retry_num = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

static esp_err_t mqtt_event_handler_cb(esp_mqtt_event_handle_t event) {
    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED:
#ifdef DEBUG_NETW
            ESP_LOGI(TAG, "MQTT connected to broker!");
#endif
            break;
        case MQTT_EVENT_DISCONNECTED:
#ifdef DEBUG_NETW
            ESP_LOGI(TAG, "MQTT disconnected!");
#endif
            break;
        default:
            break;
    }
    return ESP_OK;
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    mqtt_event_handler_cb(event_data);
}


void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();
	
    tcpip_adapter_init();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = MY_WIFI_SSID,
            .password = MY_WIFI_PASS
        },
    };

    /* Setting a password implies station will connect to all security modes including WEP/WPA.
        * However these modes are deprecated and not advisable to be used. Incase your Access point
        * doesn't support WPA2, these mode can be enabled by commenting below line */

    // if (strlen((char *)wifi_config.sta.password)) {
        // wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    // }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA) );
    ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config) );
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE)); 

    ESP_ERROR_CHECK(esp_wifi_start() );

#ifdef DEBUG_NETW
    ESP_LOGI(TAG, "wifi_init_sta finished.");
#endif

    /* Waiting until either the connection is established (WIFI_CONNECTED_BIT) or connection failed for the maximum
     * number of re-tries (WIFI_FAIL_BIT). The bits are set by event_handler() (see above) */
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            portMAX_DELAY);

    /* xEventGroupWaitBits() returns the bits before the call returned, hence we can test which event actually
     * happened. */
	if (bits & WIFI_CONNECTED_BIT) {
#ifdef DEBUG_NETW
        ESP_LOGI(TAG, "connected to ap SSID:%s", MY_WIFI_SSID);
#endif
		is_connected = 1;
    } 
    else if (bits & WIFI_FAIL_BIT) {
#ifdef DEBUG_NETW
        ESP_LOGI(TAG, "Failed to connect to SSID:%s", MY_WIFI_SSID);
#endif
		is_connected = 0;
    } 
    else {
#ifdef DEBUG_NETW
        ESP_LOGE(TAG, "UNEXPECTED EVENT");
#endif
    } 
	 
}

/**
 *      __  __  ___ _____ _____   _  _     _               
 *     |  \/  |/ _ \_   _|_   _| | || |___| |_ __  ___ _ _ 
 *     | |\/| | (_) || |   | |   | __ / -_) | '_ \/ -_) '_|
 *     |_|  |_|\__\_\|_|   |_|   |_||_\___|_| .__/\___|_|  
 *                                          |_|            
 */
void mqtt_app_start(void) {
    esp_mqtt_client_config_t mqtt_cfg = {
        .uri = MQTT_BROKER_URL,
    };
    mqtt_aqimon = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(mqtt_aqimon, ESP_EVENT_ANY_ID, mqtt_event_handler, mqtt_aqimon);
    esp_mqtt_client_start(mqtt_aqimon);
}


