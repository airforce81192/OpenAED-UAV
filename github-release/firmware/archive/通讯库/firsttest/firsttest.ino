/*
 * 天梁计划 · 开源整理说明
 * 状态：缺少依赖，无法按仓库现有内容复现。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 引用的MultiServoDroneESP32库未在原项目中找到，仅保留调用示例。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <ESP32Servo.h>
#include <MultiServoDroneESP32.h>

MultiServoDroneESP32 drone;

void setup() {
  // 设置引脚 (横滚, 俯仰, 油门, 方向, 自定义)
  drone.pinset(18, 19, 23, 5, 13);

  // 初始化库
  drone.begin();

  delay(1000);
}
void loop() {
  drone.moto(90, 90, 90, 0, 0);   //初始化
  delay(1000);
  drone.moto(90, 90, 90, 0, 90);   // 所有通道置中
  delay(1000);

  drone.moto(90, 95, 90, 10, 90);
  delay(2000);// put your main code here, to run repeatedly:

}
