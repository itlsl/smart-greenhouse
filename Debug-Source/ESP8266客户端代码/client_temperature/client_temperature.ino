#include <ESP8266WiFi.h>
#include <Ticker.h>
// 引入必要的库
#include <DHT.h>

int count = 1;    // 计数用变量
Ticker ticker1;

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
  const char* serverHost = "192.168.236.159"; // 服务器域名或IP地址
  uint16_t serverPort = 8080; // 服务器端口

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

  ticker1.attach(5, call_back);
}

void loop() {
  // 4. 接收数据
  // 函数： available(), read(), readStringUntil()
  // 检查是否有数据可读
  if (client.available()) {
    // 方法一：逐个字节读取
    // char c = client.read();
    // Serial.print(c);

    // 方法二：读取直到遇到换行符（非常常用）
    response = client.readStringUntil('\n');
    //Serial.println("收到消息: " + response);
  }
  
  if(response.equals("1") || response.equals("0"))
  {
    info_process(response);
  }

  // 5. 检查连接状态并断开
  // 函数： connected()
  if (!client.connected()) {
    Serial.println("连接已断开，尝试重新连接...");
    client.stop(); // 停止客户端
    delay(5000);
    // 这里可以添加重新连接的逻辑
  }

  if(4 == count)
  {
    send_message();
    count = 1;
  }

  delay(100); // 短暂延迟，避免循环过快
}

void info_process(String str)
{
  //继电器已关闭
  if(str.equals("1"))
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
