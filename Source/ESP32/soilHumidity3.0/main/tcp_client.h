#ifndef _TCP_CLIENT_H_
#define _TCP_CLIENT_H_

#include "esp_err.h"
#include <stdbool.h>

// WiFi配置
#define DEFAULT_WIFI_SSID           "itlsl"
#define DEFAULT_WIFI_PASSWORD       "12345678"

// 服务器配置（请根据实际情况修改）
#define TCP_SERVER_IP               "192.168.173.159"  // 服务器IP地址
#define TCP_SERVER_PORT             8080             // 服务器端口

// WiFi STA初始化
esp_err_t wifi_sta_init(void);

// TCP连接函数
int create_tcp_connection(void);
int send_tcp_data(int sockfd, const char *data, int len);
int receive_tcp_data(int sockfd, char *buffer, int buffer_len);
void close_tcp_connection(int sockfd);

// WiFi状态检查
bool is_wifi_connected(void);

#endif
