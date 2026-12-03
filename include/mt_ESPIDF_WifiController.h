
#ifndef MT_ESPIDF_WifiCONTROLLER_H
#define MT_ESPIDF_WifiCONTROLLER_H

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nvs_flash.h"

#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_err.h"



#ifdef __cplusplus
extern "C" {
#endif


int getWifiStatus();

typedef struct{
    char *ip;
    char *gw;
    char *netmask;
}wifi_statick_ip_config_t;

static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);

void wifi_init_sta(const char *ssid, const char *pass, wifi_statick_ip_config_t *static_ip_conf);

void wifi_event_connect(void (*wificonnect));
void wifi_event_disConnect(void (*wifidisconnect));



esp_err_t wifi_set_static_ip(esp_netif_t *netif);

#ifdef __cplusplus
}
#endif

#endif
