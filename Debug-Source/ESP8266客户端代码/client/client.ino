#include <ESP8266WiFi.h>
#include <Ticker.h>

int count;    // 计数用变量
Ticker ticker1;

// 1. 创建客户端对象
WiFiClient client;


void setup() {
  Serial.begin(115200);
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
    client.print("Hello from ESP8266!"); // 发送一行数据，会自动在末尾添加 \r\n

  } else {
    Serial.println("连接服务器失败！");
  }
  Serial.print("ESP8266 IP地址: ");
  Serial.println(WiFi.localIP());

  ticker1.attach(10, call_back);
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
    String response = client.readStringUntil('\n');
    Serial.println("收到消息: " + response);
  }

  // 5. 检查连接状态并断开
  // 函数： connected()
  if (!client.connected()) {
    Serial.println("连接已断开，尝试重新连接...");
    client.stop(); // 停止客户端
    delay(5000);
    // 这里可以添加重新连接的逻辑
  }
  
  delay(100); // 短暂延迟，避免循环过快
}
void call_back(void)
{
  client.print(count); // 发送一行数据，会自动在末尾添加 \r\n
  count++;
}
