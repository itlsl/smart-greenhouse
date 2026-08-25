// 引入必要的库
#include <DHT.h>

// 定义DHT11连接的引脚和传感器类型
#define DHTPIN D2      // 将DHT的数据引脚连接到ESP8266的D2（GPIO4）
#define DHTTYPE DHT11 // 传感器类型是DHT11（如果是DHT22，改为DHT22）

// 初始化DHT传感器
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  // 启动串口通信，波特率设置为115200
  Serial.begin(115200);
  Serial.println("ESP8266 DHT11温湿度测试");

  // 启动DHT传感器
  dht.begin();
}

void loop() {
  // 每次测量之间等待2秒。DHT11采样速度很慢（1Hz）
  delay(2000);

  // 读取湿度（单位：%）
  float humidity = dht.readHumidity() - 12;
  // 读取温度（单位：摄氏度）
  float temperature = dht.readTemperature() - 1;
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
  Serial.print("湿度: ");
  Serial.print(humidity);
  Serial.print(" %\t");
  Serial.print("温度: ");
  Serial.print(temperature);
  Serial.print(" °C\t");
  Serial.print("体感温度: ");
  Serial.print(heatIndex);
  Serial.println(" °C");

  // 你也可以打印一行分隔符，让数据更易读
  Serial.println("----------------------------");
}
