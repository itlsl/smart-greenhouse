/********************************************
 *项目所有的文件名：client_temperature_bafayun_v4.0
 *作者：SELSL
 *版本：v1.0
 *描述：ESP8266发别向巴法云和本地服务器推送数据信息,并接收巴法云和本地服务器的送的命令
 *其他：无
 *论坛：🕔
 *日志：初版 v1.0 2025/10/2 SELSL创建
 ********************************************/

#include <ESP8266WiFi.h>
#include <Ticker.h>
#include <DHT.h>
#include <WiFiManager.h>
#include <PubSubClient.h>

//计数用变量
int count = 1;  
//计时器，用于后期向本地服务器间隔一段时间发送数据  
Ticker ticker1;
//本地服务器接收信息条件
bool temp = false;

//定义巴法云服务器参数
const char* MQTT_SERVER = "bemfa.com";
const int MQTT_PORT = 9501;
const char* CLIENT_ID = "0cab6034d9d9f9ac42d83d388c66cf69";
const char* TOPIC = "Temperature";

//定义本地服务器参数
const char* serverHost = "192.168.173.125"; // 服务器域名或IP地址
uint16_t serverPort = 8080; // 服务器端口


// MQTT客户端对象
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

//创建客户端对象
WiFiClient client;


// 定义DHT11连接的引脚和传感器类型
#define DHTPIN D2      // 将DHT的数据引脚连接到ESP8266的D2（GPIO4）
#define DHTTYPE DHT11 // 传感器类型是DHT11（如果是DHT22，改为DHT22）

// 初始化DHT传感器
DHT dht(DHTPIN, DHTTYPE);
//湿度（单位：%）
float humidity;
//温度（单位：摄氏度）
float temperature;
//用于接收本地服务器发送来的数据
String response;

void setup() {
  Serial.begin(115200);

  //初始化GPIO引脚，方便后续采集数据和控制继电器
  gpio_init();

  //配置ESP8266连网
  wifi_init("itlsl", "12345678");
  
  //连接本地服务器
  connect_local_server(serverHost, serverPort);

  client.print("ESP8266");
  
  //Serial.println("ESP8266 DHT11温湿度测试");
  // 启动DHT传感器
  dht.begin();

  //初始化巴法云服务器
  init_bemfa_server();
  
  //定时器，每隔5秒执行一次call_back回调函数里面的操作
  ticker1.attach(5, call_back);
}

void loop() {

  //连接巴法云
  connect_bemfa_server();

  //短暂延迟，避免循环过快
  delay(5); 

  //每20秒发送MQTT数据
  send_bemfa_server(20);    

  //接收本地服务器数据
  recv_local_server();
   
  // 检查本地服务器连接状态并处理未连接状态
  if (!client.connected()) 
  {
    Serial.println("本地服务器连接已断开，尝试重新连接...");
    client.stop(); // 停止客户端
    delay(5000);
    // 这里可以添加重新连接的逻辑
    if (client.connect(serverHost, serverPort)) 
    {
      Serial.println("连接到服务器成功！");
      client.print("ESP8266");
    }
  }

  //20秒发送TCP数据
  if(4 == count)
  {
    //向本地服务器发送数据信息
    send_message();
    count = 1;
  }

  //短暂延迟，避免循环过快
  delay(100); 
}

//作用：初始化GPIO引脚，方便后续采集数据和控制继电器
//参数：无
//返回值：无
void gpio_init(void)
{
  pinMode(LED_BUILTIN, OUTPUT);   // 初始化NodeMCU控制板载LED引脚为OUTPUT
  digitalWrite(LED_BUILTIN, LOW);// 初始化LED引脚状态

  pinMode(D1, OUTPUT);   // 初始化NodeMCU控制外接LED引脚为OUTPUT
  digitalWrite(D1, HIGH);// 初始化LED引脚状态
}

//作用：配置ESP8266连网
//参数：name：要连接WiFi名字，password：要连接WiFi密码
//返回值：成功返回0
int wifi_init(String name, String password)
{
  WiFi.begin(name, password);

  while (WiFi.status() != WL_CONNECTED) 
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi 连接成功");
  return 0;
}

//功能：连接本地服务器
//参数：serverHost：本地服务器IP，serverPort：本地服务器端口
//返回值：成功返回0，失败返回-1
int connect_local_server(const char* serverHost, uint16_t serverPort)
{
  //连接至服务器
  // 函数： connect(IPAddress ip, uint16_t port) 或 connect(const char *host, uint16_t port)
  if (client.connect(serverHost, serverPort)) 
  {
    Serial.println("连接到服务器成功！");
    // 3. 发送数据
    // 函数： print(), println(), write()
    client.print("ESP8266"); // 发送一行数据，会自动在末尾添加 \r\n
  } 
  else 
  {
    Serial.println("连接服务器失败！");
    return -1;
  }
  Serial.print("ESP8266 IP地址: ");
  Serial.println(WiFi.localIP());
  
  return 0;
}

//功能：连接巴法云服务器
//参数：无
//返回值：无
void init_bemfa_server(void)
{
  // MQTT设置
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(receiveCallback);
}

//功能：定时器回调函数，每隔一段时间执行下面操作一次
//参数：无
//返回值：无
void call_back(void)
{
  count++;
}

//作用：连接巴法云
//参数：无
//返回值：无
void connect_bemfa_server(void)
{
  if (!mqtt.connected()) 
  {
    //使用MQTT连接巴法云服务器
    mqtt.setSocketTimeout(5);
    if (mqtt.connect(CLIENT_ID)) 
    {
      mqtt.subscribe(TOPIC);
      Serial.println("MQTT：巴法云服务器连接成功！");
    }
  }
  //这个函数会保持客户端与巴法云服务端的通信
  mqtt.loop();
}

//功能：每20秒先巴法云发送MQTT数据
//参数：second：时间（秒）
//返回值：无
void send_bemfa_server(int second)
{
  // 每20秒发送MQTT数据
  static unsigned long lastTime = 0;
  if (millis() - lastTime > (second * 1000)) 
  {
     // 读取湿度（单位：%）
    humidity = dht.readHumidity() - 12;
    // 读取温度（单位：摄氏度）
    temperature = dht.readTemperature() - 1;
    
    String hum = "湿度:" + String(humidity);
    String temp = "温度:" + String(temperature);
    String message = hum + "% " + temp + "度";
   
    if (mqtt.publish(TOPIC, message.c_str())) 
    {
      //Serial.println("Sent: " + message);
    }
    lastTime = millis();
  }
}

//功能: 接收本地服务器数据, 并调用处理函数
//参数: 无
//返回值: 无
void recv_local_server(void)
{
  // 接收数据本地服务器数据
  // 函数： available(), read(), readStringUntil()
  // 检查是否有数据可读
  if (client.available()) 
  {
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

  //判断数据,并触发数据处理
  if((response.equals("1") || response.equals("0")) && temp == true)
  {
    //Serial.println("Debug3");
    info_process(response);
    temp = false;
  }
}

//功能: 接收数据处理函数
//参数: str: 接收字符串
//返回值: 无
void info_process(String str)
{
  //开继电器和灯
  if(str.equals("1") || str.equals("ON"))
  {
    digitalWrite(LED_BUILTIN, LOW);
    digitalWrite(D1, HIGH);
  }
  //关继电器和灯
  else
  {
    digitalWrite(LED_BUILTIN, HIGH);
    digitalWrite(D1, LOW);
  }
}

//功能: 向本地服务器发送数据信息
//参数: 无
//返回值: 无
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

//功能: 巴法云接收回调函数
//参数: topic: 指向接收消息的主题字符串, payload: 指向消息内容的字节数组, length: 消息内容的实际长度（字节数）
//返回值: 无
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
