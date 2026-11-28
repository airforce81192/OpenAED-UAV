/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * BMM150 I2C地址0x13，读取磁场原始数据。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include "DFRobot_BMM150.h"

DFRobot_BMM150_I2C bmm150(&Wire, 0x13); // 使用正确的I2C地址

void setup() {
  Serial.begin(9600);
  Wire.begin();

  // 初始化传感器并检查返回值
  int ret = bmm150.begin();
  if (ret != BMM150_OK) {
    Serial.print("初始化失败，错误码: 0x"); Serial.println(ret, HEX);
    while(1);
  }

  // 手动设置正常模式（可选）
  bmm150.setOperationMode(0x00); // 0x00对应正常模式（根据库定义调整）
  Serial.println("传感器就绪");
}

void loop() {
  sBmm150MagData_t mag = bmm150.getGeomagneticData();
  Serial.print("X: "); Serial.print(mag.x);
  Serial.print(" μT\tY: "); Serial.print(mag.y);
  Serial.print(" μT\tZ: "); Serial.println(mag.z);
}
