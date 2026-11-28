/*
 * 天梁计划 · 开源整理说明
 * 状态：原子目录标记未成功。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留开发历史，未在本次复验。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <MPU6050_tockn.h>
#include <Wire.h>

MPU6050 mpu6050(Wire);

void setup(){
  Serial.begin(9600);
  Wire.begin();
  mpu6050.begin();
  mpu6050.calcGyroOffsets(true);
}

void loop(){
  //读取MPU6050数据\n连接方式：MPU6050连接主控板的IIC接口
  mpu6050.update();
  Serial.print("\nX轴加速度:");
  Serial.print(mpu6050.getAccX());
  Serial.print("\tY轴加速度:");
  Serial.print(mpu6050.getAccY());
  Serial.print("\tZ轴加速度:");
  Serial.println(mpu6050.getAccZ());
  Serial.print("X轴角度:");
  Serial.print(mpu6050.getAngleX());
  Serial.print("\tY轴角度:");
  Serial.print(mpu6050.getAngleY());
  Serial.print("\tZ轴角度:");
  Serial.println(mpu6050.getAngleZ());
  Serial.print("温度:");
  Serial.println(mpu6050.getTemp());
  Serial.print("###############################################");
  delay(1000);
}
