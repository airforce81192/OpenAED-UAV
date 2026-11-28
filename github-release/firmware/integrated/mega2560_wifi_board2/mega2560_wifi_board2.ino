/*
 * 天梁计划 · 开源整理说明
 * 重要：综合代码尚未经过试验，不代表可以直接用于飞行。
 * 状态：未验证的综合草稿。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 历史名称含“最终代码”，不表示测试通过；含上电动作序列及通道参数顺序不一致问题。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

/*
 * 无人机自动巡航代码（整合 GPS + MPU6050 + 5路PWM电调 + ESP8266远程坐标接收）
 * 设计意图（未验证）：启动后连接服务器并死循环等待坐标 → 收到坐标后起飞 → 自动飞向目标坐标 → 到达5米内或10秒后自动降落
 * 控制方式：离散指令（前进/左转/右转），不使用连续PID
 * 草稿设计（未验证）：GPS丢失时自动切换至加速度计航位推算（Dead Reckoning），维持导航
 * 硬件：Arduino Mega 2560 Pro，MPU6050，NEO-7M GPS，5路PWM电调，ESP8266（接Serial3）
 * 说明：无人机默认机头指向正北，通过MPU6050获取偏航角实现方向控制
 * moto(横滚左加右减91, 俯仰前加后减100, 方向92左减右加, 油门60, 最后一个90别动初始化要为0)
 */

#include <Wire.h>
#include <MPU6050_tockn.h>
#include <Servo.h>

// ==================== 引脚定义 ====================
#define ROLL_PIN     6
#define PITCH_PIN    7
#define THROTTLE_PIN 4
#define YAW_PIN      5
#define CUSTOM_PIN   2
//因为新的单片机针脚朝上所以需要调换三个端口的顺序，以及调换完成但是没有测试
// ==================== 全局对象 ====================
MPU6050 mpu6050(Wire);
Servo rollServo, pitchServo, throttleServo, yawServo, customServo;

// GPS 使用硬件串口1
#define GPSSerial Serial1

// ESP8266 使用硬件串口3（避开 PWM 引脚 2/3）
#define ESP8266Serial Serial3

// ==================== 控制参数 ====================
#define ROLL_TRIM       90
#define PITCH_TRIM      100
#define YAW_TRIM        92
#define THROTTLE_TRIM   70      // 起飞/前进/转向均用此油门
#define CUSTOM_TRIM     90

#define YAW_TOLERANCE   15      // 偏航误差允许范围（度）
#define TURN_STEP       10      // 每次转向的调整量（度）

// 自动巡航参数（目标坐标将从服务器接收）
float target_lat = 0.0;
float target_lon = 0.0;
bool coord_received = false;    // 是否已收到服务器坐标
#define TARGET_DISTANCE 5.0     // 到达目标的范围（米）
#define CRUISE_TIMEOUT  10000   // 巡航超时时间（毫秒）

// ==================== 网络参数（请修改为实际值）====================
#include "secrets.h"  // 复制 secrets.example.h 并填写本地配置；请勿提交 secrets.h

// ==================== GPS相关变量 ====================
float current_lat = 0.0, current_lon = 0.0;
bool gps_fixed = false;
unsigned long last_gps_time = 0;

// ==================== 航位推算（Dead Reckoning）相关变量 ====================
bool dead_reckoning = false;
float dr_lat = 0.0, dr_lon = 0.0;
float dr_vel_n = 0.0, dr_vel_e = 0.0;
unsigned long last_dr_time = 0;

// ==================== MPU6050偏航角相关 ====================
float yaw_offset = 0.0;

// ==================== 函数声明 ====================
// 已知问题：下方部分调用/注释按 (roll,pitch,yaw,throttle,custom) 理解参数，
// 但函数定义第三项为 throttle、第四项为 yaw；尚未统一，禁止直接实机试飞。
void moto(int roll, int pitch, int throttle, int yaw, int custom);
void updateGPS();
void parseRMC(String rmc);
float convertNMEAToDecimal(String nmeaCoord, String dir);
float calculateDistance(float lat1, float lon1, float lat2, float lon2);
float calculateBearing(float lat1, float lon1, float lat2, float lon2);
float getCurrentYaw();
void updateDeadReckoning();
void resetDeadReckoning();
void controlToTarget(float bearing);

// ==================== ESP8266 AT指令辅助函数 ====================
bool sendATCommand(String command, String expectedResponse, unsigned long timeout) {
  ESP8266Serial.println(command);
  unsigned long start = millis();
  while (millis() - start < timeout) {
    if (ESP8266Serial.available()) {
      String response = ESP8266Serial.readStringUntil('\n');
      response.trim();
      if (response.length() > 0) {
        if (expectedResponse == ">") {
          if (response.indexOf('>') != -1) return true;
        } else if (response.indexOf(expectedResponse) != -1) {
          return true;
        }
      }
    }
  }
  return false;
}

bool enterTransparentMode() {
  for (int attempt = 1; attempt <= 3; attempt++) {
    ESP8266Serial.println("AT+CIPSEND");
    unsigned long start = millis();
    while (millis() - start < 3000) {
      if (ESP8266Serial.available()) {
        if (ESP8266Serial.read() == '>') {
          return true;
        }
      }
    }
    delay(500);
  }
  return false;
}

// ==================== 等待服务器下发目标坐标（死循环直到收到有效坐标） ====================
void waitForServerCoord() {
  String receivedData = "";
  while (!coord_received) {
    // 处理ESP8266接收到的数据
    while (ESP8266Serial.available()) {
      char c = ESP8266Serial.read();
      if (c == '\n') {
        if (receivedData.length() > 0) {
          int comma = receivedData.indexOf(',');
          if (comma != -1) {
            target_lat = receivedData.substring(0, comma).toDouble();
            target_lon = receivedData.substring(comma + 1).toDouble();
            coord_received = true;
            break;  // 跳出内层while
          }
          receivedData = "";
        }
      } else if (c != '\r') {
        receivedData += c;
      }
    }
    delay(10);  // 防止CPU满载
  }
}

// ==================== 初始化ESP8266并连接到服务器 ====================
void setupESP8266() {
  ESP8266Serial.begin(9600);
  delay(2000);

  if (!sendATCommand("AT", "OK", 2000)) {
    // 若失败则死循环（可根据需要添加指示灯提示）
    while (1);
  }
  sendATCommand("ATE0", "OK", 1000);
  sendATCommand("AT+CWMODE=1", "OK", 1000);

  String cmd = "AT+CWJAP=\"" + String(WIFI_SSID) + "\",\"" + String(WIFI_PASS) + "\"";
  if (!sendATCommand(cmd, "OK", 20000)) {
    while (1);
  }

  cmd = "AT+CIPSTART=\"TCP\",\"" + String(SERVER_IP) + "\"," + String(SERVER_PORT);
  if (!sendATCommand(cmd, "CONNECT", 10000)) {
    while (1);
  }

  sendATCommand("AT+CIPMODE=1", "OK", 1000);
  delay(500);

  if (!enterTransparentMode()) {
    while (1);
  }
}

// ==================== 主初始化 ====================
void setup() {
  // 1. 初始化ESP8266并连接服务器
  setupESP8266();

  // 2. 进入死循环等待服务器坐标（24小时在线监听）
  waitForServerCoord();

  // 3. 收到坐标后，执行后续硬件初始化与飞行任务
  // （以下代码为原巡航代码的setup内容，仅做必要整合）

  // 初始化GPS串口
  GPSSerial.begin(9600);

  // 等待GPS定位成功（必须）
  while (!gps_fixed) {
    updateGPS();
    delay(100);
  }

  // 初始化MPU6050
  Wire.begin();
  mpu6050.begin();
  mpu6050.calcGyroOffsets(true);
  delay(500);
  mpu6050.update();
  yaw_offset = mpu6050.getAngleZ();

  // 初始化舵机通道
  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);
  customServo.attach(CUSTOM_PIN, 1000, 2000);

  // 初始校准动作
  moto(90, 90, 0, 90, 90);
  delay(1000);
  moto(90, 90, 90, 0, 0);
  delay(1000);
  moto(90, 90, 90, 0, 90);
  delay(1000);
  moto(0, 0, 0, 0, 0);
  delay(1000);
  moto(90, 90, 90, 0, 0);
  delay(1000);
  moto(90, 90, 90, 0, 90);
  delay(1000);

  // 起飞
  moto(90, 100, 92, 70, 90);
  delay(2000);

  // ========== 自动巡航 ==========
  unsigned long start_time = millis();
  while (true) {
    updateGPS();

    bool gps_valid = gps_fixed && (millis() - last_gps_time <= 2000);

    if (gps_valid) {
      if (dead_reckoning) {
        resetDeadReckoning();
      }
    } else {
      if (!dead_reckoning) {
        dead_reckoning = true;
        dr_lat = current_lat;
        dr_lon = current_lon;
        dr_vel_n = 0.0;
        dr_vel_e = 0.0;
        last_dr_time = millis();
      }
      updateDeadReckoning();
    }

    float cur_lat = dead_reckoning ? dr_lat : current_lat;
    float cur_lon = dead_reckoning ? dr_lon : current_lon;

    float distance = calculateDistance(cur_lat, cur_lon, target_lat, target_lon);
    float bearing = calculateBearing(cur_lat, cur_lon, target_lat, target_lon);

    if (distance <= TARGET_DISTANCE || (millis() - start_time) >= CRUISE_TIMEOUT) {
      break;
    }

    controlToTarget(bearing);
    mpu6050.update();
    delay(200);
  }

  // ========== 降落 ==========
  moto(90, 100, 92, 62, 90);
  delay(1000);
  moto(90, 100, 92, 60, 90);
  delay(3000);
  moto(90, 100, 92, 55, 90);
  delay(5000);
  moto(90, 100, 92, 50, 90);
  delay(1000);
  moto(0, 0, 0, 0, 0);

  while (1);  // 任务结束，停机
}

void loop() {
  // 所有逻辑在setup中完成
}

// ==================== 以下为原功能函数，未做任何修改 ====================

void moto(int roll, int pitch, int throttle, int yaw, int custom) {
  roll = constrain(roll, 0, 180);
  pitch = constrain(pitch, 0, 180);
  throttle = constrain(throttle, 0, 180);
  yaw = constrain(yaw, 0, 180);
  custom = constrain(custom, 0, 180);

  rollServo.write(roll);
  pitchServo.write(pitch);
  throttleServo.write(throttle);
  yawServo.write(yaw);
  customServo.write(custom);
}

void updateGPS() {
  while (GPSSerial.available()) {
    String sentence = GPSSerial.readStringUntil('\n');
    if (sentence.startsWith("$GPRMC")) {
      parseRMC(sentence);
    }
  }
}

void parseRMC(String rmc) {
  int commaIndex[12];
  int commaCount = 0;
  for (int i = 0; i < rmc.length(); i++) {
    if (rmc.charAt(i) == ',') {
      commaIndex[commaCount++] = i;
      if (commaCount >= 12) break;
    }
  }
  if (commaCount < 11) return;

  String status = rmc.substring(commaIndex[1] + 1, commaIndex[2]);
  if (status == "A") {
    String latStr = rmc.substring(commaIndex[2] + 1, commaIndex[3]);
    String latDir = rmc.substring(commaIndex[3] + 1, commaIndex[4]);
    String lonStr = rmc.substring(commaIndex[4] + 1, commaIndex[5]);
    String lonDir = rmc.substring(commaIndex[5] + 1, commaIndex[6]);

    current_lat = convertNMEAToDecimal(latStr, latDir);
    current_lon = convertNMEAToDecimal(lonStr, lonDir);
    gps_fixed = true;
    last_gps_time = millis();
  } else {
    gps_fixed = false;
  }
}

float convertNMEAToDecimal(String nmeaCoord, String dir) {
  int dotIndex = nmeaCoord.indexOf('.');
  if (dotIndex < 0) return 0.0;
  int degreeDigits = (dir == "N" || dir == "S") ? 2 : 3;
  String degreeStr = nmeaCoord.substring(0, degreeDigits);
  String minuteStr = nmeaCoord.substring(degreeDigits);
  float degree = degreeStr.toFloat();
  float minute = minuteStr.toFloat();
  float decimal = degree + minute / 60.0;
  if (dir == "S" || dir == "W") decimal = -decimal;
  return decimal;
}

float calculateDistance(float lat1, float lon1, float lat2, float lon2) {
  const float R = 6371000;
  float phi1 = radians(lat1);
  float phi2 = radians(lat2);
  float dphi = radians(lat2 - lat1);
  float dlambda = radians(lon2 - lon1);
  float a = sin(dphi / 2) * sin(dphi / 2) +
            cos(phi1) * cos(phi2) *
            sin(dlambda / 2) * sin(dlambda / 2);
  float c = 2 * atan2(sqrt(a), sqrt(1 - a));
  return R * c;
}

float calculateBearing(float lat1, float lon1, float lat2, float lon2) {
  float phi1 = radians(lat1);
  float phi2 = radians(lat2);
  float dlambda = radians(lon2 - lon1);
  float y = sin(dlambda) * cos(phi2);
  float x = cos(phi1) * sin(phi2) - sin(phi1) * cos(phi2) * cos(dlambda);
  float bearing = degrees(atan2(y, x));
  if (bearing < 0) bearing += 360;
  return bearing;
}

float getCurrentYaw() {
  float angle = mpu6050.getAngleZ() - yaw_offset;
  angle = fmod(angle, 360.0);
  if (angle < 0) angle += 360.0;
  return angle;
}

void updateDeadReckoning() {
  unsigned long now = millis();
  float dt = (now - last_dr_time) / 1000.0;
  if (dt <= 0) return;
  last_dr_time = now;

  float ax_body = mpu6050.getAccX() * 9.81;
  float ay_body = mpu6050.getAccY() * 9.81;

  float yaw_rad = radians(getCurrentYaw());

  float acc_n = ax_body * cos(yaw_rad) - ay_body * sin(yaw_rad);
  float acc_e = ax_body * sin(yaw_rad) + ay_body * cos(yaw_rad);

  dr_vel_n += acc_n * dt;
  dr_vel_e += acc_e * dt;

  float dn = dr_vel_n * dt;
  float de = dr_vel_e * dt;

  float lat_rad = radians(dr_lat);
  const float METER_PER_DEG_LAT = 111320.0;
  float meter_per_deg_lon = 111320.0 * cos(lat_rad);

  dr_lat += dn / METER_PER_DEG_LAT;
  dr_lon += de / meter_per_deg_lon;
}

void resetDeadReckoning() {
  dead_reckoning = false;
  dr_vel_n = 0.0;
  dr_vel_e = 0.0;
  dr_lat = current_lat;
  dr_lon = current_lon;
}

void controlToTarget(float bearing) {
  float yaw = getCurrentYaw();
  float error = bearing - yaw;
  if (error < -180) error += 360;
  if (error > 180) error -= 360;

  if (abs(error) > YAW_TOLERANCE) {
    if (error > 0) {
      moto(90, 100, 102, 70, 90);   // 左转
    } else {
      moto(90, 100, 82, 70, 90);    // 右转
    }
  } else {
    moto(90, 110, 92, 80, 90);      // 前进
  }
}
