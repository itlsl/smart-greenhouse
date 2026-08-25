#ifndef __MQTT_H__
#define __MQTT_H__

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "driver/gpio.h"

#define GPIO2    GPIO_NUM_2
#define GPIO27    GPIO_NUM_27

// 巴法云MQTT配置
#define BEMFA_MQTT_ADDRESS    "mqtt://bemfa.com"
#define BEMFA_MQTT_PORT       9501                        // 巴法云端口
#define BEMFA_MQTT_CLIENT     "0cab6034d9d9f9ac42d83d388c66cf69"                  // 替换为你的巴法云私钥
#define BEMFA_MQTT_USERNAME   ""                          // 巴法云不需要用户名
#define BEMFA_MQTT_PASSWORD   ""                          // 巴法云不需要密码

// 巴法云主题设置 (私钥+主题号)
#define BEMFA_PUB_TOPIC       "soilHumidity"      // 发布主题
#define BEMFA_SUB_TOPIC       "soilHumidity"      // 订阅主题 (双向通信使用相同主题)

// 事件组定义
#define WIFI_CONNECT_BIT     BIT0
extern EventGroupHandle_t   s_wifi_ev;

// MQTT客户端操作句柄
extern esp_mqtt_client_handle_t s_mqtt_client;

// MQTT连接标志
extern bool s_is_mqtt_connected;


/**
 * MQTT连接事件处理函数
 */
void bemfa_mqtt_event_handler(void* event_handler_arg,
                                    esp_event_base_t event_base,
                                    int32_t event_id,
                                    void* event_data);

/**
 * 启动巴法云MQTT连接
 */
void bemfa_mqtt_start(void);

/**
 * 向巴法云发布消息
 */
void bemfa_publish_message(const char* message);



#endif
