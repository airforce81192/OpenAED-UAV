/*
 * 天梁计划 · 开源整理说明
 * 重要：综合代码尚未经过试验，不代表可以直接用于飞行。
 * 状态：原目录标记未测试。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留导航方案草稿；含固定PWM输出和GPS失效航位推算，不代表可用飞控。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include <MPU6050_tockn.h>
#include <Servo.h>
#include <TinyGPS++.h> // 必须安装 TinyGPS++ 库

// ==================== 引脚定义 ====================
#define ROLL_PIN     2
#define PITCH_PIN    3
#define THROTTLE_PIN 4
#define YAW_PIN      5
#define CUSTOM_PIN   6
#define GPSSerial    Serial1

// ==================== 全局对象 ====================
MPU6050 mpu6050(Wire);
Servo rollServo, pitchServo, throttleServo, yawServo, customServo;
TinyGPSPlus gps;

// ==================== 临界值与限制 (严格遵守) ====================
const int BASE_ROLL     = 91;   // 范围 81 - 101
const int BASE_PITCH    = 100;  // 范围 90 - 110
const int BASE_YAW      = 92;   // 范围 82 - 102
const int BASE_THROTTLE = 60;   // 范围 45 - 75
const int FIXED_CUSTOM  = 90;   // 必须为 90

// ==================== 目标参数 ====================
float target_lat = 31.486511;
float target_lon = 121.828338;
const float TARGET_DIST = 5.0;      // 5米判定到达
const unsigned long MAX_FLY_TIME = 10000; // 10秒强制降落

// 运行变量
unsigned long takeoff_time = 0;
bool is_flying = false;
float yaw_offset = 0;

void setup() {
  Serial.begin(115200);
  GPSSerial.begin(9600);
  Wire.begin();
  mpu6050.begin();
  mpu6050.calcGyroOffsets(true);

  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);
  customServo.attach(CUSTOM_PIN, 1000, 2000);

  // --- 必须包含的初始化序列 ---
  moto(90, 90, 0, 90, 90);    delay(1000);
  moto(90, 90, 90, 0, 0);     delay(1000);
  moto(90, 90, 90, 0, 90);    delay(1000);
  moto(0, 0, 0, 0, 0);        delay(1000);
  moto(90, 90, 90, 0, 0);     delay(1000);
  moto(90, 90, 90, 0, 90);    delay(1000);

  // 等待 GPS 锁定 (稳健性要求)
  Serial.println("Waiting for GPS...");
  while (!gps.location.isValid()) {
    smartDelay(500);
  }

  // 记录起飞前的偏航偏移（假设机头朝北）
  mpu6050.update();
  yaw_offset = mpu6050.getAngleZ();

  // --- 起飞 ---
  Serial.println("Takeoff!");
  moto(BASE_ROLL, BASE_PITCH, BASE_YAW, 70, FIXED_CUSTOM); // 初始起飞推力
  takeoff_time = millis();
  is_flying = true;
}

void loop() {
  if (!is_flying) return;

  mpu6050.update();
  smartDelay(0); // 驱动 GPS 解析

  unsigned long current_time = millis();
  unsigned long elapsed = current_time - takeoff_time;

  // 1. 检查强制降落条件：超时10秒 OR 到达目的地
  float dist_to_target = calculateDistance(gps.location.lat(), gps.location.lng(), target_lat, target_lon);

  if (elapsed >= MAX_FLY_TIME || dist_to_target <= TARGET_DIST) {
    performLanding();
    is_flying = false;
    return;
  }

  // 2. 巡航导航逻辑
  float target_bearing = calculateBearing(gps.location.lat(), gps.location.lng(), target_lat, target_lon);
  float current_yaw = fmod(mpu6050.getAngleZ() - yaw_offset, 360.0);
  if (current_yaw < 0) current_yaw += 360;

  float error = target_bearing - current_yaw;
  if (error < -180) error += 360;
  if (error > 180) error -= 360;

  // 根据偏航误差调整方向，严格限制在 BASE_YAW ± 10
  int steer = BASE_YAW;
  if (error > 10) steer = BASE_YAW + 8;  // 左偏调优
  else if (error < -10) steer = BASE_YAW - 8; // 右偏调优

  // 巡航指令：保持前进
  moto(BASE_ROLL, BASE_PITCH + 5, steer, 68, FIXED_CUSTOM);
}

// ==================== 核心控制函数 (带严格限程) ====================
void moto(int roll, int pitch, int yaw, int throttle, int custom) {
  // 强制执行你的临界值约束
  roll     = constrain(roll,     BASE_ROLL - 10,  BASE_ROLL + 10);
  pitch    = constrain(pitch,    BASE_PITCH - 10, BASE_PITCH + 10);
  yaw      = constrain(yaw,      BASE_YAW - 10,   BASE_YAW + 10);
  throttle = constrain(throttle, BASE_THROTTLE - 15, BASE_THROTTLE + 15);
  custom   = 90; // 强制固定

  rollServo.write(roll);
  pitchServo.write(pitch);
  yawServo.write(yaw);
  throttleServo.write(throttle);
  customServo.write(custom);
}

// ==================== 稳健降落序列 ====================
void performLanding() {
  Serial.println("Landing Sequence Start...");
  moto(90, 100, 92, 62, 90); delay(1000);
  moto(90, 100, 92, 60, 90); delay(3000);
  moto(90, 100, 92, 55, 90); delay(1000);
  moto(90, 100, 92, 50, 90); delay(500);
  moto(0, 0, 0, 0, 0);
  Serial.println("Halted.");
}

// ==================== 工具函数 ====================

// 阻塞式等待且不丢失 GPS 数据
static void smartDelay(unsigned long ms) {
  unsigned long start = millis();
  do {
    while (GPSSerial.available()) gps.encode(GPSSerial.read());
  } while (millis() - start < ms);
}

float calculateDistance(float lat1, float lon1, float lat2, float lon2) {
  return (float)TinyGPSPlus::distanceBetween(lat1, lon1, lat2, lon2);
}

float calculateBearing(float lat1, float lon1, float lat2, float lon2) {
  return (float)TinyGPSPlus::courseTo(lat1, lon1, lat2, lon2);
}
