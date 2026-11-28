/*
 * 天梁计划 · 开源整理说明
 * 状态：历史实验，验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留开发历史，未在本次复验。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

/*
 * GPS 测试程序 - 使用 TinyGPSPlus 库
 * 硬件: Arduino Mega 2560 Pro
 * GPS: NEO-7M, 连接至 Serial1 (9600 baud)
 * 输出: 串口监视器 (115200 baud)
 */

#include <TinyGPS++.h>

// 创建 TinyGPSPlus 对象
TinyGPSPlus gps;

// 定义串口
#define GPS_SERIAL Serial1
#define DEBUG_SERIAL Serial

// 上次输出时间，用于控制打印频率（每秒一次）
unsigned long lastPrint = 0;

void setup() {
  DEBUG_SERIAL.begin(115200);
  GPS_SERIAL.begin(9600);
  DEBUG_SERIAL.println(F("=== TinyGPSPlus GPS Test ==="));
  DEBUG_SERIAL.println(F("等待 GPS 定位..."));
}

void loop() {
  // 不断将 GPS 数据喂给库
  while (GPS_SERIAL.available()) {
    char c = GPS_SERIAL.read();
    gps.encode(c);
  }

  // 每秒打印一次最新数据
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();
    printGPSInfo();
  }
}

/**
 * 打印当前有效的 GPS 信息
 */
void printGPSInfo() {
  DEBUG_SERIAL.println(F("----------------------------------------"));

  // 检查定位是否有效
  if (gps.location.isValid()) {
    DEBUG_SERIAL.print(F("纬度: "));
    DEBUG_SERIAL.print(gps.location.lat(), 6);
    DEBUG_SERIAL.print(F("°"));
    if (gps.location.lat() > 0) DEBUG_SERIAL.print(F("N  "));
    else DEBUG_SERIAL.print(F("S  "));

    DEBUG_SERIAL.print(F("经度: "));
    DEBUG_SERIAL.print(gps.location.lng(), 6);
    DEBUG_SERIAL.print(F("°"));
    if (gps.location.lng() > 0) DEBUG_SERIAL.print(F("E"));
    else DEBUG_SERIAL.print(F("W"));
    DEBUG_SERIAL.println();
  } else {
    DEBUG_SERIAL.println(F("❌ 无有效定位"));
  }

  // 日期和时间（UTC）
  if (gps.date.isValid() && gps.time.isValid()) {
    DEBUG_SERIAL.print(F("日期: "));
    DEBUG_SERIAL.print(gps.date.year());
    DEBUG_SERIAL.print(F("-"));
    DEBUG_SERIAL.print(gps.date.month());
    DEBUG_SERIAL.print(F("-"));
    DEBUG_SERIAL.print(gps.date.day());
    DEBUG_SERIAL.print(F("  时间: "));
    DEBUG_SERIAL.print(gps.time.hour());
    DEBUG_SERIAL.print(F(":"));
    DEBUG_SERIAL.print(gps.time.minute());
    DEBUG_SERIAL.print(F(":"));
    DEBUG_SERIAL.print(gps.time.second());
    DEBUG_SERIAL.println(F(" UTC"));
  } else {
    DEBUG_SERIAL.println(F("⏰ 日期/时间无效"));
  }

  // 速度 (km/h)
  if (gps.speed.isValid()) {
    DEBUG_SERIAL.print(F("速度: "));
    DEBUG_SERIAL.print(gps.speed.kmph(), 1);
    DEBUG_SERIAL.println(F(" km/h"));
  }

  // 航向 (度)
  if (gps.course.isValid()) {
    DEBUG_SERIAL.print(F("航向: "));
    DEBUG_SERIAL.print(gps.course.deg(), 1);
    DEBUG_SERIAL.println(F("°"));
  }

  // 海拔 (米)
  if (gps.altitude.isValid()) {
    DEBUG_SERIAL.print(F("海拔: "));
    DEBUG_SERIAL.print(gps.altitude.meters(), 1);
    DEBUG_SERIAL.println(F(" m"));
  }

  // 卫星数量
  DEBUG_SERIAL.print(F("卫星数: "));
  DEBUG_SERIAL.println(gps.satellites.value());

  // HDOP（水平精度因子，越小越好）
  if (gps.hdop.isValid()) {
    DEBUG_SERIAL.print(F("HDOP: "));
    DEBUG_SERIAL.println(gps.hdop.hdop());
  }

  DEBUG_SERIAL.println();
}
