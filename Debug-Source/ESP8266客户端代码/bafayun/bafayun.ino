#include <WiFiManager.h>
#include <PubSubClient.h>
#include <ESP8266WiFi.h>

// 配置
const char* MQTT_SERVER = "bemfa.com";
const int MQTT_PORT = 9501;
const char* CLIENT_ID = "0cab6034d9d9f9ac42d83d388c66cf69";
const char* TOPIC = "Temperature";

// 对象
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

void setup() {
  Serial.begin(115200);
  
  // WiFi连接
  WiFiManager wifiManager;
  wifiManager.autoConnect("itlsl", "12345678");
  
  // MQTT设置
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(receiveCallback);
}

void loop() {
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();
  
  // 每5秒发送数据
  static unsigned long lastTime = 0;
  if (millis() - lastTime > 5000) {
    sendData();
    lastTime = millis();
  }
  
  delay(10);
}

// 连接MQTT
void connectMQTT() {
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
  Serial.println("Received: " + msg);
  
  // 处理命令
  if (msg == "ON") {
    digitalWrite(LED_BUILTIN, LOW);
  } else if (msg == "OFF") {
    digitalWrite(LED_BUILTIN, HIGH);
  }
}

// 发送数据
void sendData() {
  String data = "Hello from ESP8266 - " + String(millis());
  if (mqtt.publish(TOPIC, data.c_str())) {
    Serial.println("Sent: " + data);
  }
}
