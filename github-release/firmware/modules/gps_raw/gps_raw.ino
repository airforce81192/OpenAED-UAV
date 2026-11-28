/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 使用 SoftwareSerial(13,12)，GPS 与调试串口均为115200。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <SoftwareSerial.h>
SoftwareSerial ss(13, 12);  // RX,TX

String gngga;             // 存储GNGGA语句
String info[15];          // 存储解析后的字段
int commaPosition;

String getTime()  { return info[1]; }
String getLat()   { return info[2]; }
String getLng()   { return info[4]; }
String getStatus(){ return info[6]; }

void setup() {
  Serial.begin(115200);
  ss.begin(115200);
  Serial.println("Waiting for GPS data...");
}

void loop() {
  static String buffer;

  // 读取数据到缓冲区，按行处理
  while (ss.available()) {
    char c = ss.read();
    if (c == '\n') {
      processLine(buffer);
      buffer = "";
    } else if (c != '\r') {
      buffer += c;
    }
    delay(1); // 稍作延时
  }
}

void processLine(String line) {
  // 检查是否为GNGGA或GPGGA语句
  if (line.startsWith("$GNGGA") || line.startsWith("$GPGGA")) {
    gngga = line;
    // 解析字段
    for (int i = 0; i < 15; i++) {
      commaPosition = gngga.indexOf(',');
      if (commaPosition != -1) {
        info[i] = gngga.substring(0, commaPosition);
        gngga = gngga.substring(commaPosition + 1);
      } else {
        // 处理最后一个字段
        info[i] = gngga;
        gngga = "";
      }
    }
    // 输出解析结果
    Serial.println("time: " + getTime());
    Serial.println("lat: " + getLat());
    Serial.println("lng: " + getLng());
    Serial.println("status: " + getStatus());
    Serial.println("-------------------");
  }
}
