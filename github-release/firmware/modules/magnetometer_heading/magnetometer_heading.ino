/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 仅计算平面磁场角度，未做倾斜补偿。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include "DFRobot_BMM150.h"
#include <math.h> // 包含数学函数

DFRobot_BMM150_I2C bmm150(&Wire, 0x13);

void setup() {
  Serial.begin(9600);
  Wire.begin();

  int ret = bmm150.begin();
  if (ret != BMM150_OK) {
    Serial.print("初始化失败，错误码: 0x"); Serial.println(ret, HEX);
    while(1);
  }

  bmm150.setOperationMode(0x00); // 设置正常模式
  Serial.println("传感器就绪");
}

void loop() {
  sBmm150MagData_t mag = bmm150.getGeomagneticData();

  // 计算X-Y平面上的角度（以X轴为基准）
  float angle = atan2(mag.y, mag.x) * 180.0 / PI; // 弧度转角度

  // 转换到0~360度范围
  if (angle <= 0) {
    angle += 360;
  }

  // 输出原始数据和角度
  Serial.print("X: "); Serial.print(mag.x);
  Serial.print(" μT\tY: "); Serial.print(mag.y);
  Serial.print(" μT\t角度: "); Serial.print(angle);
  Serial.println("°");

  delay(500); // 适当延时
}
