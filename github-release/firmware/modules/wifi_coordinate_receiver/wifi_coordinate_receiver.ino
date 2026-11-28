/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * Mega2560 Serial3接ESP8266，接收两个数并打印；飞控调用仍为注释占位。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

//#include <SoftwareSerial.h>

// 软串口：RX = 3（接 ESP8266 TX），TX = 2（接 ESP8266 RX）
//SoftwareSerial espSerial(15, 14);
#define espSerial Serial3
// ========== 请修改为你的实际参数 ==========
#include "secrets.h"  // 复制 secrets.example.h 并填写本地配置；请勿提交 secrets.h

// 接收缓冲区
String receivedData = "";
double num1 = 0.0, num2 = 0.0;

// 发送 AT 指令并等待预期响应（支持多行响应和特殊字符 '>'）
bool sendATCommand(String command, String expectedResponse, unsigned long timeout) {
  espSerial.println(command);
  Serial.print("[发送] ");
  Serial.println(command);

  unsigned long start = millis();
  while (millis() - start < timeout) {
    if (espSerial.available()) {
      String response = espSerial.readStringUntil('\n');
      response.trim();
      if (response.length() > 0) {
        Serial.print("[收到] ");
        Serial.println(response);
        if (expectedResponse == ">") {
          // 特殊处理：只要收到 '>' 字符即成功（可能单独一行或行内包含）
          if (response.indexOf('>') != -1) {
            return true;
          }
        } else if (response.indexOf(expectedResponse) != -1) {
          return true;
        }
      }
    }
  }
  Serial.println("[超时] 未收到预期响应");
  return false;
}

// 专门用于进入透传：发送 AT+CIPSEND 并等待 '>'
bool enterTransparentMode() {
  // 最多重试 3 次
  for (int attempt = 1; attempt <= 3; attempt++) {
    Serial.print("尝试进入透传模式 (第");
    Serial.print(attempt);
    Serial.println("次)");

    espSerial.println("AT+CIPSEND");
    unsigned long start = millis();
    while (millis() - start < 3000) {
      if (espSerial.available()) {
        char c = espSerial.read();
        if (c == '>') {
          Serial.println("[收到] >");
          return true;
        }
        // 可选：打印收到的其他字符用于调试
        // Serial.write(c);
      }
    }
    // 清空缓冲区
    while (espSerial.available()) espSerial.read();
    delay(500);
  }
  Serial.println("[错误] 无法进入透传模式");
  return false;
}

void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);
  Serial.println("\n=== Arduino 启动，开始配置 ESP8266 ===");
  delay(2000);

  // 1. 测试 AT
  if (!sendATCommand("AT", "OK", 2000)) {
    Serial.println("错误：ESP8266 无响应，请检查接线和电源");
    while (1);
  }

  // 2. 关闭回显
  sendATCommand("ATE0", "OK", 1000);

  // 3. 设置 WiFi 模式为 Station
  sendATCommand("AT+CWMODE=1", "OK", 1000);

  // 4. 连接 WiFi
  String cmd = "AT+CWJAP=\"" + String(WIFI_SSID) + "\",\"" + String(WIFI_PASS) + "\"";
  if (sendATCommand(cmd, "OK", 20000)) {  // 增加超时到20秒
    Serial.println("WiFi 连接成功");
  } else {
    Serial.println("WiFi 连接失败，请检查 SSID 和密码");
  }

  // 5. 查询 IP 地址
  sendATCommand("AT+CIFSR", "OK", 3000);

  // 6. 连接服务器 TCP
  cmd = "AT+CIPSTART=\"TCP\",\"" + String(SERVER_IP) + "\"," + String(SERVER_PORT);
  if (!sendATCommand(cmd, "CONNECT", 10000)) {
    Serial.println("错误：无法连接服务器，请检查 IP、端口和防火墙");
    while (1);
  }
  Serial.println("TCP 连接服务器成功");

  // 7. 开启透传模式
  sendATCommand("AT+CIPMODE=1", "OK", 1000);

  // 等待模块稳定
  delay(500);

  // 8. 进入透传发送状态（重试机制）
  if (enterTransparentMode()) {
    Serial.println("已进入透传模式，等待服务器数据...");
    Serial.println("提示：发送 +++ 可退出透传，退出后可手动发 AT 指令");
  } else {
    Serial.println("进入透传模式失败，将只转发串口数据（不解析）");
  }
}

void loop() {
  // 1. 处理 ESP8266 接收到的数据（服务器下发的数据）
  while (espSerial.available()) {
    char c = espSerial.read();
    if (c == '\n') {
      if (receivedData.length() > 0) {
        int comma = receivedData.indexOf(',');
        if (comma != -1) {
          num1 = receivedData.substring(0, comma).toDouble();
          num2 = receivedData.substring(comma + 1).toDouble();
          Serial.print("收到数据 -> num1=");
          Serial.print(num1);
          Serial.print(", num2=");
          Serial.println(num2);
          // 在这里调用你的飞控函数
          // updateFlightControl(num1, num2);
        } else {
          Serial.print("收到未知格式: ");
          Serial.println(receivedData);
        }
        receivedData = "";
      }
    } else if (c != '\r') {
      receivedData += c;
    }
  }

  // 2. 将用户从串口监视器输入的数据转发给 ESP8266（方便手动调试）
  while (Serial.available()) {
    char ch = Serial.read();
    espSerial.write(ch);
  }
}
