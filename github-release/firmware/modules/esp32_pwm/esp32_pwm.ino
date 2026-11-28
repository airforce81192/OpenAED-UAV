/*
 * 天梁计划 · 开源整理说明
 * 状态：原父目录标记成功，未在本次复验。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 实际定义5个PWM输出，原注释称6通道；moto参数顺序见函数定义，部分示例顺序不一致。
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
  Serial.println("无人机飞行控制器初始化完成 - 6通道版本");
}

void loop() {
  // 6通道控制示例
  //格式: moto(横滚, 俯仰, 方向, 油门)
  moto(90, 90, 90, 0, 0);   //初始化
  delay(2000);
  moto(90, 90, 90, 0, 90);   // 所有通道置中
  delay(2000);

  moto(90, 0, 0, 0, 90);
  delay(2000);

  moto(0, 90, 0, 0, 90);
  delay(2000);

  moto(0, 0, 90, 0, 90);   // 回到中间
  delay(2000);
  moto(0, 0, 0, 90, 90);   // 回到中间
  delay(2000);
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

  // 调试信息
  Serial.print("MOTO: R=");
  Serial.print(roll);
  Serial.print(", P=");
  Serial.print(pitch);
  Serial.print(", T=");
  Serial.print(throttle);
  Serial.print(", Y=");
  Serial.print(yaw);
  Serial.print(", C=");
  Serial.println(custom);
}
