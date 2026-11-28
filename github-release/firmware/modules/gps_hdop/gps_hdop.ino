/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * SoftwareSerial(19,18) 与目标开发板的兼容性需核对；HDOP文字评级不是实测精度结论。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <SoftwareSerial.h>
SoftwareSerial ss(19, 18);  // RX=4, TX=3

// 全局变量声明
String gngga;             // 存储原始GNGGA/GPGGA语句
String info[15];          // 存储解析后的字段
int commaPosition;

// 数据获取函数------------------------------------------------
String getTime()   { return info[1]; }   // UTC时间
String getLat()    { return info[2]; }   // 纬度
String getLng()    { return info[4]; }   // 经度
String getStatus() { return info[6]; }   // 定位状态
String getHDOP()   { return info[8]; }   // 水平定位精度因子 <- 新增HDOP获取

// 精度评估函数------------------------------------------------
String evaluateAccuracy(float hdop) {
  if (hdop <= 1.0) return "极高 (军用级)";
  else if (hdop <= 2.0) return "高 (民用最佳)";
  else if (hdop <= 5.0) return "中等 (常规导航)";
  else if (hdop <= 10.0) return "低 (基础定位)";
  else return "极低 (不可靠)";
}

void processLine(String line) {
  if (line.startsWith("$GNGGA") || line.startsWith("$GPGGA")) {
    gngga = line;

    // 解析字段
    for (int i = 0; i < 15; i++) {
      commaPosition = gngga.indexOf(',');
      if (commaPosition != -1) {
        info[i] = gngga.substring(0, commaPosition);
        gngga = gngga.substring(commaPosition + 1);
      } else {
        info[i] = gngga;
        gngga = "";
      }
    }

    // 输出基本信息
    Serial.println("UTC时间: " + getTime());
    Serial.println("纬度: " + getLat() + info[3]);  // 添加半球信息
    Serial.println("经度: " + getLng() + info[5]);  // 添加半球信息

    // 定位状态检测
    String status = getStatus();
    Serial.print("定位状态: ");
    if (status == "0") Serial.println("无效定位");
    else if (status == "1") Serial.println("单点定位");
    else if (status == "2") Serial.println("差分定位");
    else Serial.println("未知状态");

    // 精度检测（仅在有效定位时显示）
    if (status != "0") {
      // HDOP有效性检查
      if (getHDOP().length() > 0) {
        float hdopValue = getHDOP().toFloat();
        Serial.print("HDOP: ");
        Serial.println(hdopValue, 1);  // 显示1位小数

        // 精度评估
        Serial.print("定位精度: ");
        Serial.println(evaluateAccuracy(hdopValue));

        // 附加卫星信息
        Serial.println("可见卫星: " + info[7]);
      } else {
        Serial.println("HDOP数据无效");
      }
    }
    Serial.println("-------------------");
  }
}

void setup() {
  Serial.begin(9600);
  ss.begin(9600);
  Serial.println("Waiting for GPS data...");
}

void loop() {
  static String buffer;

  while (ss.available()) {
    char c = ss.read();
    if (c == '\n') {
      processLine(buffer);
      buffer = "";
    } else if (c != '\r') {
      buffer += c;
    }
    delay(1);
  }
}
