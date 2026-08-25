#include "tcp_client.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include <lwip/netdb.h>

static const char *TAG = "wifi";

// WiFi连接状态标志
static bool wifi_connected = false;
static esp_ip4_addr_t sta_ip = {0};

/** 事件回调函数 */
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{   
    if(event_base == WIFI_EVENT) {
        switch (event_id) {
        case WIFI_EVENT_STA_START:
            esp_wifi_connect();
            break;
        case WIFI_EVENT_STA_CONNECTED:
            ESP_LOGI(TAG, "connected to AP");
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            esp_wifi_connect();
            wifi_connected = false;
            ESP_LOGI(TAG, "connect to the AP fail, retry now");
            break;
        default:
            break;
        }
    }
    
    if(event_base == IP_EVENT) {
        switch(event_id) {
        case IP_EVENT_STA_GOT_IP:
            ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
            sta_ip = event->ip_info.ip;
            wifi_connected = true;
            ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&sta_ip));
            break;
        }
    }
}

// WiFi STA初始化
esp_err_t wifi_sta_init(void)
{   
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    // 注册事件
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL));

    // WiFi配置
    wifi_config_t wifi_config = { 
        .sta = { 
            .ssid = DEFAULT_WIFI_SSID,
            .password = DEFAULT_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
        },
    };
    
    // 启动WiFi
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "wifi_init_sta finished.");
    return ESP_OK;
}

// 检查WiFi连接状态
bool is_wifi_connected(void)
{
    return wifi_connected;
}

// 创建TCP连接
int create_tcp_connection(void)
{
    struct sockaddr_in dest_addr;
    dest_addr.sin_addr.s_addr = inet_addr(TCP_SERVER_IP);
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(TCP_SERVER_PORT);
    
    int sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (sock < 0) {
        ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
        return -1;
    }
    
    ESP_LOGI(TAG, "Socket created, connecting to %s:%d", TCP_SERVER_IP, TCP_SERVER_PORT);
    
    int err = connect(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (err != 0) {
        ESP_LOGE(TAG, "Socket unable to connect: errno %d", errno);
        close(sock);
        return -1;
    }
    
    ESP_LOGI(TAG, "Successfully connected to server");
    return sock;
}

// 发送TCP数据
int send_tcp_data(int sockfd, const char *data, int len)
{
    if (sockfd < 0) return -1;
    
    int to_send = len;
    while (to_send > 0) {
        int sent = send(sockfd, data + (len - to_send), to_send, 0);
        if (sent < 0) {
            ESP_LOGE(TAG, "Error occurred during sending: errno %d", errno);
            return -1;
        }
        to_send -= sent;
    }
    return len;
}

// 接收TCP数据
int receive_tcp_data(int sockfd, char *buffer, int buffer_len)
{
    if (sockfd < 0) return -1;
    
    int len = recv(sockfd, buffer, buffer_len - 1, 0);
    if (len < 0) {
        ESP_LOGE(TAG, "Error occurred during receiving: errno %d", errno);
        return -1;
    } else if (len == 0) {
        ESP_LOGI(TAG, "Connection closed by server");
        return 0;
    }
    
    return len;
}

// 关闭TCP连接
void close_tcp_connection(int sockfd)
{
    if (sockfd >= 0) {
        close(sockfd);
    }
}
