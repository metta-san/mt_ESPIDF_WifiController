
#include "mt_ESPIDF_WifiController.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nvs_flash.h"

#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_err.h"


static const char *TAG = "wifi_sta";

// wifi接続ステータス
int isWifiConnect;
int isStaticIp;

esp_netif_t *sta_netif;

int getWifiStatus() {return isWifiConnect;}

char *wifi_ssid;    // wifi ssid用文字列のアドレス
char *wifi_pass;    // wifi pass用文字列のアドレス

char *wifi_local_ip;    // wifi localip
char *wifi_gw;          // wifi gateway
char *wifi_netmask = "255.255.255.0";    // wifi netmask


void (*ifwificonnect)(void);    // wifi接続時実行する関数
void (*ifwifidisconnect)(void); // wifi切断時実行する関数

// wifi接続時処理
void wifi_event_connect(void (*wificonnect)){
    if (wificonnect != NULL) ifwificonnect = wificonnect;
}

// wifi切断時処理
void wifi_event_disConnect(void (*wifidisconnect)){
    if (wifidisconnect != NULL) ifwifidisconnect = wifidisconnect;
}

void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) 
    {
        switch (event_id)
        {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "WiFi Started");
                esp_wifi_connect();
                break;
            
            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "WiFi Connected");
                // 固定ip
                if (isStaticIp) ESP_ERROR_CHECK(wifi_set_static_ip(sta_netif));

                break;

            case WIFI_EVENT_STA_DISCONNECTED: // wifi切断時処理

                isWifiConnect = false;

                ESP_LOGW(TAG, "WiFi Disconnected");

                if (ifwifidisconnect != NULL) ifwifidisconnect();

                esp_wifi_connect();

                break;
        }
    }
    else if (event_base == IP_EVENT) 
    {
        switch (event_id)
        {
        case IP_EVENT_STA_GOT_IP: // wifi接続時処理
            {
                isWifiConnect = true;

                ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
                ESP_LOGI(TAG, "IP Address: " IPSTR, IP2STR(&event->ip_info.ip));
                
                if (ifwificonnect != NULL) ifwificonnect();

                break;
            }
        }
    }
}



// wifi初期化
void wifi_init_sta(const char *ssid, const char *pass, wifi_statick_ip_config_t *static_ip_conf)
{
    wifi_ssid = (char*)ssid;
    wifi_pass = (char*)pass;

    
    ESP_ERROR_CHECK(nvs_flash_init());

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    sta_netif = esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));


    ESP_ERROR_CHECK(esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL
    ));

    ESP_ERROR_CHECK(esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        NULL
    ));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    wifi_config_t wifi_config = {};

    strcpy((char*)wifi_config.sta.ssid, wifi_ssid);
    strcpy((char*)wifi_config.sta.password, wifi_pass);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WEP;

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

    ESP_ERROR_CHECK(esp_wifi_start());

    isStaticIp = static_ip_conf != NULL;

    if (isStaticIp) {
        wifi_local_ip   = static_ip_conf->ip;
        wifi_gw         = static_ip_conf->gw;
        wifi_netmask    = static_ip_conf->netmask;
    }
}


// IP固定時処理

esp_err_t wifi_set_static_ip(esp_netif_t *netif)
{
    ESP_ERROR_CHECK(esp_netif_dhcpc_stop(netif));

    esp_netif_ip_info_t ip_info = {};

    esp_netif_str_to_ip4(wifi_local_ip, &ip_info.ip);
    esp_netif_str_to_ip4(wifi_gw, &ip_info.gw);
    esp_netif_str_to_ip4(wifi_netmask, &ip_info.netmask);

    ESP_ERROR_CHECK(esp_netif_set_ip_info(netif, &ip_info));

    return ESP_OK;
}
