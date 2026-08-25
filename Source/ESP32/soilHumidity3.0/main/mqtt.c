#include "mqtt.h"

bool s_is_mqtt_connected = false;
EventGroupHandle_t   s_wifi_ev = NULL;
esp_mqtt_client_handle_t s_mqtt_client = NULL;

static const char* TAG = "mqtt";
/**
 * MQTT连接事件处理函数
 */
void bemfa_mqtt_event_handler(void* event_handler_arg,
                                    esp_event_base_t event_base,
                                    int32_t event_id,
                                    void* event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;

    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:  // 连接成功
            ESP_LOGI(TAG, "巴法云MQTT连接成功");
            s_is_mqtt_connected = true;
            
            // 连接成功后订阅主题
            int msg_id = esp_mqtt_client_subscribe(client, BEMFA_SUB_TOPIC, 1);
            ESP_LOGI(TAG, "订阅主题: %s, msg_id: %d", BEMFA_SUB_TOPIC, msg_id);
            break;
            
        case MQTT_EVENT_DISCONNECTED:   // 连接断开
            ESP_LOGI(TAG, "MQTT连接断开");
            s_is_mqtt_connected = false;
            break;
            
        case MQTT_EVENT_SUBSCRIBED:     // 订阅成功
            ESP_LOGI(TAG, "订阅成功, msg_id=%d", event->msg_id);
            break;
            
        case MQTT_EVENT_UNSUBSCRIBED:   // 取消订阅
            ESP_LOGI(TAG, "取消订阅, msg_id=%d", event->msg_id);
            break;
            
        case MQTT_EVENT_PUBLISHED:      // 发布成功
            ESP_LOGI(TAG, "消息发布成功, msg_id=%d", event->msg_id);
            break;
            
        case MQTT_EVENT_DATA:           // 收到数据
            {
                // 提取主题和数据
                char topic[100] = {0};
                char data[100] = {0};
                
                int topic_len = (event->topic_len < sizeof(topic)-1) ? event->topic_len : sizeof(topic)-1;
                int data_len = (event->data_len < sizeof(data)-1) ? event->data_len : sizeof(data)-1;
                
                memcpy(topic, event->topic, topic_len);
                topic[topic_len] = '\0';
                
                memcpy(data, event->data, data_len);
                data[data_len] = '\0';
                
                //ESP_LOGI(TAG, "收到巴法云消息:");
                //ESP_LOGI(TAG, "主题: %s", topic);
                //ESP_LOGI(TAG, "数据: %s", data);
                
                // 这里可以添加消息处理逻辑
                if (strstr(data, "ON") != NULL) 
				{
                    //ESP_LOGI(TAG, "执行: 打开LED");
					gpio_set_level(GPIO2, 1);
					gpio_set_level(GPIO27, 1);
                } 
				else if (strstr(data, "OFF") != NULL) 
				{
                    //ESP_LOGI(TAG, "执行: 关闭LED");
					gpio_set_level(GPIO2, 0);
					gpio_set_level(GPIO27, 0);
                }
            }
            break;
            
        case MQTT_EVENT_ERROR:          // 错误事件
            ESP_LOGI(TAG, "MQTT错误事件");
            if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
                ESP_LOGI(TAG, "传输错误: %s", esp_err_to_name(event->error_handle->esp_transport_sock_errno));
            }
            break;
            
        default:
            break;
    }
}

/**
 * 启动巴法云MQTT连接
 */
void bemfa_mqtt_start(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        .broker = {
            .address = {
                .uri = BEMFA_MQTT_ADDRESS,
                .port = BEMFA_MQTT_PORT,
            },
        },
        .credentials = {
            .client_id = BEMFA_MQTT_CLIENT,
            .username = BEMFA_MQTT_USERNAME,
            .authentication = {
                .password = BEMFA_MQTT_PASSWORD
            }
        }
    };
    
    ESP_LOGI(TAG, "连接巴法云MQTT...");
    ESP_LOGI(TAG, "服务器: %s:%d", BEMFA_MQTT_ADDRESS, BEMFA_MQTT_PORT);
    ESP_LOGI(TAG, "客户端ID: %s", BEMFA_MQTT_CLIENT);
    
    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(s_mqtt_client, ESP_EVENT_ANY_ID, bemfa_mqtt_event_handler, NULL);
    esp_mqtt_client_start(s_mqtt_client);
}

/**
 * 向巴法云发布消息
 */
void bemfa_publish_message(const char* message)
{
    if (s_is_mqtt_connected && s_mqtt_client) 
	{
       esp_mqtt_client_publish(s_mqtt_client, BEMFA_PUB_TOPIC, 
                                           message, strlen(message), 1, 0);
        //ESP_LOGI(TAG, "发布消息: %s, msg_id: %d", message, msg_id);
    } 
	else 
	{
        ESP_LOGE(TAG, "MQTT未连接，无法发布消息");
    }
    ESP_LOGE(TAG, "-----------------------------");
}
