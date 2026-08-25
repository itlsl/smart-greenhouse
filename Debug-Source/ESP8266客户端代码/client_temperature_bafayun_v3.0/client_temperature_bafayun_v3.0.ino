#include <ESP8266WiFi.h>
#include <Ticker.h>
#include <DHT.h>
#include <WiFiManager.h>
#include <PubSubClient.h>

int count = 1;    // 计数用变量
Ticker ticker1;
bool temp = false;

// 配置
const char* MQTT_SERVER = "bemfa.com";
const int MQTT_PORT = 9501;
const char* CLIENT_ID = "0cab6034d9d9f9ac42d83d388c66cf69";
const char* TOPIC = "Temperature";

const char* serverHost = "192.168.236.159"; // 服务器域名或IP地址
  uint16_t serverPort = 8080; // 服务器端口


// MQTT客户端对象
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// 1. 创建客户端对象
WiFiClient client;


// 定义DHT11连接的引脚和传感器类型
#define DHTPIN D2      // 将DHT的数据引脚连接到ESP8266的D2（GPIO4）
#define DHTTYPE DHT11 // 传感器类型是DHT11（如果是DHT22，改为DHT22）

// 初始化DHT传感器
DHT dht(DHTPIN, DHTTYPE);
// 湿度（单位：%）
float humidity;
// 温度（单位：摄氏度）
float temperature;

String response;

void setup() {
  Serial.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);   // 初始化NodeMCU控制板载LED引脚为OUTPUT
  digitalWrite(LED_BUILTIN, LOW);// 初始化LED引脚状态

  pinMode(D1, OUTPUT);   // 初始化NodeMCU控制外接LED引脚为OUTPUT
  digitalWrite(D1, HIGH);// 初始化LED引脚状态
  
  WiFi.begin("itlsl", "12345678");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi 连接成功");

  // 2. 连接至服务器
  // 函数： connect(IPAddress ip, uint16_t port) 或 connect(const char *host, uint16_t port)
  

  if (client.connect(serverHost, serverPort)) {
    Serial.println("连接到服务器成功！");

    // 3. 发送数据
    // 函数： print(), println(), write()
    client.print("已经成功连接"); // 发送一行数据，会自动在末尾添加 \r\n

  } else {
    Serial.println("连接服务器失败！");
  }
  Serial.print("ESP8266 IP地址: ");
  Serial.println(WiFi.localIP());

  Serial.println("ESP8266 DHT11温湿度测试");
  // 启动DHT传感器
  dht.begin();

  // MQTT设置
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(receiveCallback);

  ticker1.attach(5, call_back);
}

void loop() {

  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();

  delay(5); // 短暂延迟，避免循环过快

  // 每20秒发送MQTT数据
  static unsigned long lastTime = 0;
  if (millis() - lastTime > 20000) {
    sendData();
    lastTime = millis();
  }

  
  
  // 4. 接收数据
  // 函数： available(), read(), readStringUntil()
  // 检查是否有数据可读
  if (client.available()) {
    response = "";
    temp = true;
    //Serial.println("Debug2");
    while(client.available())
    {
     // 方法一：逐个字节读取
      char c = client.read();
      //Serial.print(c);
      if('\n' == c)
      {
        //问题：为什么这个调试输出有问题，一直输出不了        
        Serial.println("Debug1");
        break;
      }
      response += c;
    }

    // 方法二：读取直到遇到换行符（非常常用）
    //这个会使本地服务器发送的数据接收变慢
    //response = client.readStringUntil('\n');
    //Serial.println("收到消息: " + response);
  }
  
  if((response.equals("1") || response.equals("0")) && temp == true)
  {
    Serial.println("Debug3");
    info_process(response);
    temp = false;
  }

  // 5. 检查连接状态并断开
  // 函数： connected()
  if (!client.connected()) {
    Serial.println("本地服务器连接已断开，尝试重新连接...");
    client.stop(); // 停止客户端
    delay(5000);
    // 这里可以添加重新连接的逻辑
    if (client.connect(serverHost, serverPort)) {
      Serial.println("连接到服务器成功！");
    }
  }

//20秒发送TCP数据
  if(4 == count)
  {
    send_message();
    count = 1;
  }
  delay(100); // 短暂延迟，避免循环过快
}

void info_process(String str)
{
  
  if(str.equals("1") || str.equals("ON"))
  {
    digitalWrite(LED_BUILTIN, LOW);
    digitalWrite(D1, HIGH);
  }
  else
  {
    digitalWrite(LED_BUILTIN, HIGH);
    digitalWrite(D1, LOW);
  }
}

void send_message(void)
{
  // 读取湿度（单位：%）
  humidity = dht.readHumidity() - 12;
  // 读取温度（单位：摄氏度）
  temperature = dht.readTemperature() - 1;
  // 读取温度（单位：华氏度）
  // float fahrenheit = dht.readTemperature(true);
  // 检查读取是否成功
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("读取DHT传感器失败！");
    return;
  }

  // 计算体感温度（热指数，单位：摄氏度）
  float heatIndex = dht.computeHeatIndex(temperature, humidity, false);

  // 将数据打印到串口监视器
//  Serial.print("湿度: ");
//  Serial.print(humidity);
//  Serial.print(" %\t");
//  Serial.print("温度: ");
//  Serial.print(temperature);
//  Serial.print(" °C\t");
//  Serial.print("体感温度: ");
//  Serial.print(heatIndex);
//  Serial.println(" °C");
//
//  // 你也可以打印一行分隔符，让数据更易读
//  Serial.println("----------------------------");

  String hum = "湿度:" + String(humidity);
  String temp = "温度:" + String(temperature);
  String message = hum + "% " + temp + "度";
  client.print(message);
}


void call_back(void)
{
  count++;
}

// 连接MQTT
void connectMQTT() {
  // 设置更短的超时时间
  mqtt.setSocketTimeout(5);
  if (mqtt.connect(CLIENT_ID)) {
    mqtt.subscribe(TOPIC);
    Serial.println("MQTT Connected");
  }
}

// 接收消息
void receiveCallback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  //Serial.println("Received: " + msg);
  
  // 处理命令
  if(msg.equals("ON") || msg.equals("OFF"))
  {
    info_process(msg);
  }
  
}

// 发送数据
void sendData() {
  // 读取湿度（单位：%）
  humidity = dht.readHumidity() - 12;
  // 读取温度（单位：摄氏度）
  temperature = dht.readTemperature() - 1;
  
  String hum = "湿度:" + String(humidity);
  String temp = "温度:" + String(temperature);
  String message = hum + "% " + temp + "度";
 
  if (mqtt.publish(TOPIC, message.c_str())) {
    //Serial.println("Sent: " + message);
  }
 }
