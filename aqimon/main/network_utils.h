#ifndef INC_NETWORK_UTILS_H_
#define INC_NETWORK_UTILS_H_

#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include "freertos/semphr.h"
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "mqtt_client.h"



// --- Network & MQTT Configuration ---
#define MY_WIFI_SSID           "mywifissdid"
#define MY_WIFI_PASS           "mywifipaswd"
#define MQTT_BROKER_URL     	"mqtt://172.16.11.22:1883"


#define WIFI_MAXIMUM_RETRY  20
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

// #define DEBUG_NETW

/** Initialize Wi-Fi station mode and wait for a connection or retry failure. */
void wifi_init_sta(void);

/** Create and start the MQTT client and register MQTT event handling. */
void mqtt_app_start(void);


#endif /* INC_NETWORK_UTILS_H_ */