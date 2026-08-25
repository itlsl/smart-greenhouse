#include <WiFiManager.h> // 包含WiFi管理器库
#include <PubSubClient.h> // 包含用于MQTT的PubSubClient库
#include <ESP8266WiFi.h> // 包含ESP8266 WiFi库
#include <Ticker.h>
#include <DHT.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include <ESP8266WebServer.h>

#define buttonPin D3            // 按钮引脚D3
// 定义WiFi Manager对象
WiFiManager wifi;
// MQTT服务器的地址和端口
const char* mqttserver = "bemfa.com";
const int prot = 9501;
// 定义WiFi客户端对象
WiFiClient ClientA;
// 定义PubSubClient对象
PubSubClient ClientB(ClientA);
Ticker ticker;
int count;
bool temp = false;


#define DHTPIN D5//esp8266开发板的D4引脚定义为数据输入，也可以写成esp8266芯片的2脚定义为数据输入#define DHTPIN 2
#define DHTTYPE DHT11//使用的模块是DHT11
DHT dht(DHTPIN, DHTTYPE); //数据输入和模块类型传递给测量函数


void setup() {
  // 初始化串口通信
  Serial.begin(9600);

  pinMode(LED_BUILTIN, OUTPUT);   // 初始化NodeMCU控制板载LED引脚为OUTPUT
  digitalWrite(LED_BUILTIN, LOW);// 初始化LED引脚状态

  pinMode(D2, OUTPUT);   // 初始化NodeMCU控制外接LED引脚为OUTPUT
  digitalWrite(D2, HIGH);// 初始化LED引脚状态

  pinMode(D2, OUTPUT);   // 初始化NodeMCU控制外接LED引脚为OUTPUT
  digitalWrite(D1, HIGH);// 初始化LED引脚状态
  
  // 设置MQTT服务器和端口
  ClientB.setServer(mqttserver, prot);
  Serial.println("");
  
  // 建立WiFiManager对象
   WiFiManager wifiManager;
    
   // 自动连接WiFi。以下语句的参数是连接ESP8266时的WiFi名称
   //wifiManager.autoConnect("itlsl2");
    
   // 如果您希望该WiFi添加密码，可以使用以下语句：
   wifiManager.autoConnect("itlsl2", "12345678lsl");
   
  // 设置MQTT订阅回调函数
  ClientB.setCallback(receiveCallback);

  ticker.attach(1, tickerCount);  

  // OTA设置并启动
  ArduinoOTA.setHostname("itlsl2");
  ArduinoOTA.setPassword("12345678lsl");
  ArduinoOTA.begin();
  
  Serial.println("OTA ready");
}
 
void loop() {
  ArduinoOTA.handle();
  // 等待10毫秒
  delay(10);
  // 如果MQTT客户端已连接，则执行循环
  if (ClientB.connected()) {
    // 循环处理MQTT消息
    ClientB.loop();
    if (count >= 10){
      pubMQTTmsg();
      count = 0;
    }   
  } else {
    // 尝试连接到MQTT服务器
    connectMQTTServer();
  }
  // 等待1秒钟
  delay(1000);
}

void tickerCount(){
  count++;
}
// 连接到MQTT服务器的函数
void connectMQTTServer() {
  // 客户端ID
  String clientId = "0cab6034d9d9f9ac42d83d388c66cf69";
  
  // 使用clientId连接到MQTT服务器
  if (ClientB.connect(clientId.c_str())) {
    // 延迟200毫秒
    delay(200);
    // 如果状态为0（已连接）并且订阅了"MQTT"主题，则打印连接成功的消息
    if (ClientB.state() == 0 && ClientB.subscribe("Temperature")) {
      Serial.println("Connected successfully!");
    }
    
  } else {
    // 打印连接失败的消息
    Serial.println("Failed to connect!");
  }
  
}

// 收到信息后的回调函数
void receiveCallback(char* topic, byte* payload, unsigned int length) {
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println("");
  Serial.print("Message Length(Bytes) ");
  Serial.println(length);
 
  if ((char)payload[0] == 'O' && (char)payload[1] == 'N') {     
    digitalWrite(LED_BUILTIN, LOW);  // 则点亮LED。
    digitalWrite(D2, LOW);  // 则点亮LED。
    digitalWrite(D1, LOW);  // 则开关。
    Serial.println("LED ON");
  } 
  if((char)payload[0] == 'O' && (char)payload[1] == 'F' && (char)payload[2] == 'F'){                           
    digitalWrite(LED_BUILTIN, HIGH); // 否则熄灭LED。
    digitalWrite(D2, HIGH);
    digitalWrite(D1, HIGH);
    Serial.println("LED OFF");
  }
}

// 发布信息
void pubMQTTmsg(){
  
  float h = dht.readHumidity() + 20;//读取湿度
  float t = dht.readTemperature() - 5;//读取温度

//  Serial.print("当前湿度：");//发送字符“当前湿度：”
//  Serial.print(h);//发送湿度值
//  Serial.println("%");//发送湿度符号
//
//  Serial.print("当前温度:");//发送字符“当前温度：”
//  Serial.print(t);//发送温度值
//  Serial.println("℃");//发送温度符号

  if(temp)
  {
    // 建立发布信息。
    String messageString = "当前湿度：" + String(h) + "%"; 
    char publishMsg[messageString.length() + 1];   
    strcpy(publishMsg, messageString.c_str());
    if(ClientB.publish("Temperature", publishMsg)){
    //Serial.println("Publish message:");Serial.println(publishMsg);    
    } else {
      //Serial.println("Message Publish Failed."); 
    }
    temp = false;
  }
  else
  {
    // 建立发布信息。
    String messageString = "当前温度:" + String(t) + "℃"; 
    char publishMsg[messageString.length() + 1];   
    strcpy(publishMsg, messageString.c_str());
    if(ClientB.publish("Temperature", publishMsg)){
    //Serial.println("Publish message:");Serial.println(publishMsg);    
    } else {
      //Serial.println("Message Publish Failed."); 
    }
    temp = true;
  }

  
}
