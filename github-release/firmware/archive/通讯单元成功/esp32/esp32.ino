/*
 * 天梁计划 · 开源整理说明
 * 状态：历史实验，验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 原父目录标记成功；未在本次复验，不作为综合系统验证结论。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <ESP32Servo.h>

// 创建伺服对象
Servo rollServo, pitchServo, throttleServo, yawServo;

// 引脚定义 - ESP32 D1 R32
#define ROLL_PIN 3
#define PITCH_PIN 5
#define THROTTLE_PIN 6
#define YAW_PIN 9

void setup() {
  Serial.begin(115200);

  // 允许ESP32Servo库分配定时器
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 设置频率
  rollServo.setPeriodHertz(50);    // 标准50Hz伺服频率
  pitchServo.setPeriodHertz(50);
  throttleServo.setPeriodHertz(50);
  yawServo.setPeriodHertz(50);

  // 附加伺服对象到引脚，明确指定脉宽范围
  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);

  // 初始化通道值 - 所有通道置中，油门最低
  moto(90, 90, 0, 90);

  // 添加初始化延迟，让模块稳定
  delay(1000);

  Serial.println("无人机飞行控制器初始化完成");
}

void loop() {
  // 在这里编写您的飞行控制序列
  // 格式: moto(横滚, 俯仰, 方向, 油门); delay(持续时间);

  // 示例飞行序列:
  moto(90, 90, 90, 0);
  delay(3000);

  moto(90, 90, 100, 0);
  delay(2000);

  moto(90, 100, 90, 0);
  delay(2000);

  moto(100, 90, 90, 0);
  delay(2000);
  moto(90, 90, 90, 90);
  delay(3000);
}

// 主控制函数 - 设置所有通道值
void moto(int roll, int pitch, int throttle, int yaw) {
  // 约束输入值在有效范围内
  roll = constrain(roll, 0, 180);
  pitch = constrain(pitch, 0, 180);
  throttle = constrain(throttle, 0, 180);
  yaw = constrain(yaw, 0, 180);

  // 输出到伺服
  rollServo.write(roll);
  pitchServo.write(pitch);
  throttleServo.write(throttle);
  yawServo.write(yaw);

  // 调试信息
  Serial.print("MOTO: R=");
  Serial.print(roll);
  Serial.print(", P=");
  Serial.print(pitch);
  Serial.print(", T=");
  Serial.print(throttle);
  Serial.print(", Y=");
  Serial.println(yaw);
}

// ========== 辅助函数 (可选使用) ==========

// 起飞 - 增加油门到指定百分比
void takeOff(int percent) {
  int throttleValue = map(constrain(percent, 0, 100), 0, 100, 0, 180);
  moto(90, 90, throttleValue, 90);
  Serial.print("起飞: 油门=");
  Serial.println(percent);
}

// 降落 - 减少油门到最低
void land() {
  moto(90, 90, 0, 90);
  Serial.println("降落");
}

// 悬停 - 保持水平姿态
void hover() {
  moto(90, 90, 90, 90);
  Serial.println("悬停");
}
