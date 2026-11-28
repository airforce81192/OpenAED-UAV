/*
 * 天梁计划 · 开源整理说明
 * 状态：历史实验，验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 原父目录标记成功；未在本次复验，不作为综合系统验证结论。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <ESP32Servo.h>

// 创建伺服对象 - 6通道
Servo rollServo, pitchServo, throttleServo, yawServo, customServo;

// 引脚定义 - 更改为ESP32兼容的引脚
#define ROLL_PIN 18
#define PITCH_PIN 19
#define THROTTLE_PIN 23
#define YAW_PIN 5
#define CUSTOM_PIN 13  // 新增自定义通道引脚

void setup() {
  Serial.begin(115200);
  unsigned long startTime = millis();
  // 允许ESP32分配定时器
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 附加伺服对象到引脚
  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);
  customServo.attach(CUSTOM_PIN, 1000, 2000);  // 新增

  // 初始化通道值
  moto(90, 90, 0, 90, 90);
  delay(1000);
  moto(90, 90, 90, 0, 0);   //初始化
  delay(1000);
  moto(90, 90, 90, 0, 90);   // 所有通道置中
  delay(1000);
  //初始化设置

  startTime = millis();
  while (millis() - startTime < 3000) {//三秒钟延时
    // 6通道控制示例
    //格式: moto(临界值横滚左加右减94, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)

    moto(94, 100, 92, 5, 90);
    delay(2000);
  }

  moto(94, 0, 0, 0, 90);
    delay(2000);
    moto(0, 100, 0, 0, 90);
    delay(2000);
    moto(0, 0, 92, 0, 90);
    delay(2000);
    moto(0, 0, 0, 5, 90);
    delay(2000);
  moto(95, 95, 90, 0, 0);
}

void loop() {

}

// 主控制函数 - 6通道版本
void moto(int roll, int pitch, int throttle, int yaw, int custom) {
  // 约束输入值在有效范围内
  roll = constrain(roll, 0, 180);
  pitch = constrain(pitch, 0, 180);
  throttle = constrain(throttle, 0, 180);
  yaw = constrain(yaw, 0, 180);
  custom = constrain(custom, 0, 180);

  // 输出到伺服
  rollServo.write(roll);
  pitchServo.write(pitch);
  throttleServo.write(throttle);
  yawServo.write(yaw);
  customServo.write(custom);

}
