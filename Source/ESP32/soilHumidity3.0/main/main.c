#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "tcp_client.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "soil_humidity.h"
#include "mqtt.h"

static const char* TAG = "main";

char buffer[128];
char buffer2[128];

int sockfd = 0;

// TCP客户端任务函数
void tcp_client_task(void *pvParameters)
{
        
        
    

    while(1) {
        // 发送数据到服务器
        snprintf(buffer, sizeof(buffer), "现在土壤湿度占比: %.2f %%\n", get_temp());
        int sent = send_tcp_data(sockfd, buffer, strlen(buffer));
        if (sent < 0) {
            printf("发送数据失败，尝试重连...\n");
            //close_tcp_connection(sockfd);
            vTaskDelay(pdMS_TO_TICKS(2000));
            //sockfd = create_tcp_connection();
            if (sockfd < 0) 
			{
				continue;
			}
			else
			{
				memset(buffer, 0, sizeof(buffer));
				strcpy(buffer, "ESP32SOIL");
				if(send_tcp_data(sockfd, buffer, strlen(buffer)) < 0)
				{
					printf("标志数据发送失败");
				}
			}
        }
        
        //printf("发送: %s", buffer);
        
               
        vTaskDelay(pdMS_TO_TICKS(15000)); // 15秒发送一次

    }
}

void tcp_client_recv(void *pvParameters)
{
	// 等待WiFi连接成功
    while(!is_wifi_connected()) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        printf("等待WiFi连接...\n");
    }
    
    printf("WiFi已连接，开始TCP连接...\n");


	// 创建TCP连接
    while ((sockfd = create_tcp_connection()) < 0) 
	{
        vTaskDelay(pdMS_TO_TICKS(3000)); // 3秒发送一次
        printf("TCP服务器连接失败\n");
    }
    
    printf("TCP连接成功，开始通信...\n");

	// TCP通信循环
    char buffer2[128];
 	
 	strcpy(buffer2, "ESP32SOIL");
	if(send_tcp_data(sockfd, buffer2, strlen(buffer2)) < 0)
	{
		printf("标志数据发送失败");
	}


    char buffer[128];
	while(1)
	{
	 	// 接收服务器响应
        int received = receive_tcp_data(sockfd, buffer, sizeof(buffer)-1);
        if (received > 0) 
		{
            buffer[received] = '\0';
            //printf("接收: %s", buffer);
			if(NULL != strstr(buffer, "1"))
			{
				//ESP_LOGI(TAG, "执行: 打开LED");
				gpio_set_level(GPIO2, 1);
				gpio_set_level(GPIO27, 1);
			}
			if(NULL != strstr(buffer, "0"))
			{
				//ESP_LOGI(TAG, "执行: 关闭LED");
				gpio_set_level(GPIO2, 0);
				gpio_set_level(GPIO27, 0);
			}
        } 
		else if (received == 0) 
		{
            printf("服务器断开连接\n");
            close_tcp_connection(sockfd);
            vTaskDelay(pdMS_TO_TICKS(2000));
            sockfd = create_tcp_connection();
            if (sockfd < 0) continue;
        }
	}

}

void app_main(void)
{
	//初始化LED的GPIO管脚，设置成输出
     gpio_config_t gpio2 =
     {
         .intr_type = GPIO_INTR_DISABLE,     //禁止中断
         .mode = GPIO_MODE_OUTPUT,           //输出模式
         .pin_bit_mask = (1ull<<GPIO2),   //GPIO引脚号
         .pull_down_en = GPIO_PULLDOWN_DISABLE,//下拉禁止
         .pull_up_en = GPIO_PULLUP_DISABLE,   //上拉禁止
     };
     ESP_ERROR_CHECK(gpio_config(&gpio2));
	//初始化继电器的GPIO管脚，设置成输出
     gpio_config_t gpio27 =
     {
         .intr_type = GPIO_INTR_DISABLE,     //禁止中断
         .mode = GPIO_MODE_OUTPUT,           //输出模式
         .pin_bit_mask = (1ull<<GPIO27),   //GPIO引脚号
         .pull_down_en = GPIO_PULLDOWN_DISABLE,//下拉禁止
         .pull_up_en = GPIO_PULLUP_DISABLE,   //上拉禁止
     };
     ESP_ERROR_CHECK(gpio_config(&gpio27));

    // NVS初始化
    nvs_flash_init();

	temp_ntc_init();
    
    // WiFi STA工作模式初始化
    wifi_sta_init();
    
    // 创建TCP客户端任务
	
    xTaskCreate(tcp_client_recv, "tcp_client_recv", 4096, NULL, 5, NULL);

    xTaskCreate(tcp_client_task, "tcp_client", 4096, NULL, 4, NULL);
    

	bemfa_mqtt_start();

    while(1) 
	{
		snprintf(buffer2, sizeof(buffer2), "现在土壤湿度占比: %.2f %%\n", get_temp());

		if (s_is_mqtt_connected) 
		{
            // 每15秒发送一条消息到巴法云
        	bemfa_publish_message(buffer2);
        } 
		else 
		{
            ESP_LOGI(TAG, "等待MQTT连接...");
        }
        vTaskDelay(pdMS_TO_TICKS(15000));
   }
}
