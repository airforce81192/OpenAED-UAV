/*
 * 天梁计划 · 开源整理说明
 * 状态：原子目录标记未成功。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留开发历史，未在本次复验。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include <MPU6050_tockn.h>
#include <Servo.h>
#include <TinyGPS++.h>

// ==================== 硬件与引脚定义 ====================
MPU6050 mpu6050(Wire);
Servo rollServo, pitchServo, yawServo, throttleServo, customServo; // 注意对象顺序无影响
TinyGPSPlus gps;

#define GPSSerial Serial1
#define ROLL_PIN     2
#define PITCH_PIN    3
#define YAW_PIN      4      // 偏航通道改为4（原油门通道，根据实际接线调整）
#define THROTTLE_PIN 5      // 油门通道改为5（原偏航通道）
#define CUSTOM_PIN   6

// ==================== 目标坐标与参数 ====================
const float TARGET_LAT = 31.486511;
const float TARGET_LON = 121.828338;
const float TARGET_RADIUS = 5.0;
const unsigned long MAX_FLIGHT_TIME = 5000;

// 悬停临界值 (横滚,俯仰,偏航,油门,备用)
const int C_ROLL     = 91;   // ±10
const int C_PITCH    = 100;  // ±10
const int C_YAW      = 92;   // ±10
const int C_THROTTLE = 60;   // -15 / +10
const int C_CUSTOM   = 90;

// ==================== 全局变量 ====================
float curr_lat = 0, curr_lon = 0;
bool gps_fixed = false;
unsigned long startTime = 0;
unsigned long last_control_time = 0;
bool enable_limits = false;

// ==================== 核心控制函数（参数顺序：横滚,俯仰,偏航,油门,备用） ====================
void moto(int r, int p, int y, int t, int c) {
  if (enable_limits) {
    r = constrain(r, C_ROLL - 10, C_ROLL + 10);
    p = constrain(p, C_PITCH - 10, C_PITCH + 10);
    y = constrain(y, C_YAW - 10, C_YAW + 10);
    t = constrain(t, C_THROTTLE - 15, C_THROTTLE + 10); // 油门限幅
  }
  rollServo.write(r);
  pitchServo.write(p);
  yawServo.write(y);
  throttleServo.write(t);
  customServo.write(c);
}

// ==================== 导航辅助 ====================
float getTargetBearing(float lat1, float lon1, float lat2, float lon2) {
  return (float)TinyGPSPlus::courseTo(lat1, lon1, lat2, lon2);
}
float getDistanceToTarget(float lat1, float lon1, float lat2, float lon2) {
  return (float)TinyGPSPlus::distanceBetween(lat1, lon1, lat2, lon2);
}

// ==================== 初始化序列 ====================
void executeInitSequence() {
  enable_limits = false;
  // 原顺序 (roll,pitch,throttle,yaw) → 新顺序 (roll,pitch,yaw,throttle)
  moto(90, 90, 90, 0, 90);   delay(1000);  // 油门0
  moto(90, 90, 0, 90, 0);    delay(1000);  // 偏航0，油门90
  moto(90, 90, 90, 0, 90);   delay(1000);
  moto(0, 0, 0, 0, 0);       delay(1000);
  moto(90, 90, 0, 90, 0);    delay(1000);
  moto(90, 90, 90, 0, 90);   delay(1000);
  Serial.println("初始化解锁完成");
}

// ==================== 降落序列 ====================
void executeLandSequence() {
  enable_limits = true;
  moto(90, 80, 92, 65, 90);  delay(1000); // 后仰减速，油门65
  moto(90, 85, 92, 63, 90);  delay(500);  // 油门63
  enable_limits = false;
  moto(90, 90, 92, 0, 90);   delay(1000); // 油门0
  moto(0, 0, 0, 0, 0);
  Serial.println("已降落并关车");
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  GPSSerial.begin(9600);
  Wire.begin();

  mpu6050.begin();
  mpu6050.calcGyroOffsets(true);

  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  customServo.attach(CUSTOM_PIN, 1000, 2000);

  executeInitSequence();

  Serial.println("等待GPS信号...");
  while (!gps_fixed) {
    while (GPSSerial.available()) {
      if (gps.encode(GPSSerial.read())) {
        if (gps.location.isValid()) {
          curr_lat = gps.location.lat();
          curr_lon = gps.location.lng();
          gps_fixed = true;
        }
      }
    }
  }
  Serial.println("GPS已定位，准备起飞！");

  enable_limits = true;
  moto(C_ROLL, 96, C_YAW, 70, 90); // 起飞：横滚91，俯仰96，偏航92，油门70
  delay(1000);

  startTime = millis();
}

// ==================== LOOP ====================
void loop() {
  while (GPSSerial.available()) gps.encode(GPSSerial.read());
  mpu6050.update();

  if (gps.location.isValid()) {
    curr_lat = gps.location.lat();
    curr_lon = gps.location.lng();
  }

  unsigned long now = millis();
  unsigned long elapsed = now - startTime;

  float dist = getDistanceToTarget(curr_lat, curr_lon, TARGET_LAT, TARGET_LON);
  float target_bearing = getTargetBearing(curr_lat, curr_lon, TARGET_LAT, TARGET_LON);

  if (dist < TARGET_RADIUS || elapsed >= MAX_FLIGHT_TIME) {
    executeLandSequence();
    while (1);
  }

  if (now - last_control_time >= 50) {
    last_control_time = now;

    float current_yaw = mpu6050.getAngleZ();
    float yaw_error = target_bearing - current_yaw;
    int yaw_adj = (int)(yaw_error * 0.5);
    int outYaw = C_YAW + constrain(yaw_adj, -8, 8);

    float roll_angle = mpu6050.getAngleX();
    int outRoll = C_ROLL - (int)(roll_angle * 0.4);

    int outPitch = C_PITCH;
    if (abs(yaw_error) < 20) {
      outPitch = 105;
    } else {
      outPitch = 100;
    }

    int outThrottle = 68; // 巡航油门

    // 参数顺序：横滚,俯仰,偏航,油门,备用
    moto(outRoll, outPitch, outYaw, outThrottle, 90);
  }
}
