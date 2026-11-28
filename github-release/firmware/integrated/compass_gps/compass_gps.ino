/*
 * 天梁计划 · 开源整理说明
 * 重要：综合代码尚未经过试验，不代表可以直接用于飞行。
 * 状态：未试验的综合草稿。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * high/forward/turnr/turnl 为占位接口；GPS 经度解析存在已知限制。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include "DFRobot_BMM150.h"
#include <math.h>
#include <SoftwareSerial.h>

// 磁力计设置
DFRobot_BMM150_I2C bmm150(&Wire, 0x13);
const uint8_t SAMPLE_SIZE = 20;
float rawXBuffer[SAMPLE_SIZE];
float rawYBuffer[SAMPLE_SIZE];
uint8_t bufferIndex = 0;
float currentHeading = 0.0;

// GPS设置
SoftwareSerial ss(4, 3);  // RX=4, TX=3
float targetLat = 39.9042; // 北京天安门纬度
float targetLon = 116.4074; // 北京天安门经度
float currentLat = 0.0;
float currentLon = 0.0;

// 导航设置
const float ERROR_THRESHOLD = 10.0; // 10°误差阈值
const float MIN_DISTANCE = 10.0;   // 最小前进距离(米)
bool hasTarget = true;             // 始终有目标

// 磁力计处理函数
void processMagnetometer();
void sortBuffer(float *buf, uint8_t size);

// GPS处理函数
void processGPS();
float convertToDegrees(String raw, String dir);

// 导航函数
float calculateBearing(float lat1, float lon1, float lat2, float lon2);
float calculateDistance(float lat1, float lon1, float lat2, float lon2);
void navigateToTarget();

// 无人机控制函数
void high(float meters);
void forward(float distance);
void turnr(float angle);
void turnl(float angle);

void setup() {
  Serial.begin(9600);
  ss.begin(9600);
  Wire.begin();

  // 初始化磁力计
  if(bmm150.begin() != BMM150_OK) {
    while(1); // 卡住
  }
  bmm150.setOperationMode(0x00);

  // 设置固定目标
  Serial.print("目标位置: ");
  Serial.print(targetLat, 6);
  Serial.print(", ");
  Serial.println(targetLon, 6);

  // 初始化高度
  high(50); // 设计意图：高度50米；high() 尚未实现，不会实现实际高度控制。
}

void loop() {
  // 处理GPS数据
  processGPS();

  // 处理磁力计数据
  processMagnetometer();

  // 执行导航
  if(currentLat != 0 && currentLon != 0) {
    navigateToTarget();
  }

  delay(100); // 主循环延迟
}

// =============== 无人机控制函数 ===============
void high(float meters) {
  // TODO（未实现）：此处仅为飞控接口占位，没有实际控制输出。
}

void forward(float distance) {
  // TODO（未实现）：此处仅为飞控接口占位，没有实际控制输出。
  Serial.print("前进: ");
  Serial.print(distance);
  Serial.println("米");
}

void turnr(float angle) {
  // TODO（未实现）：此处仅为飞控接口占位，没有实际控制输出。
  Serial.print("右转: ");
  Serial.print(angle);
  Serial.println("度");
}

void turnl(float angle) {
  // TODO（未实现）：此处仅为飞控接口占位，没有实际控制输出。
  Serial.print("左转: ");
  Serial.print(angle);
  Serial.println("度");
}

// =============== 导航核心函数 ===============
void navigateToTarget() {
  // 计算到目标的距离和方位角
  float distance = calculateDistance(currentLat, currentLon, targetLat, targetLon);
  float targetBearing = calculateBearing(currentLat, currentLon, targetLat, targetLon);

  // 计算角度差（考虑360°环绕）
  float angleDiff = targetBearing - currentHeading;
  if (angleDiff > 180) angleDiff -= 360;
  if (angleDiff < -180) angleDiff += 360;

  // 允许10°误差
  if (abs(angleDiff) > ERROR_THRESHOLD) {
    if (angleDiff > 0) {
      turnr(angleDiff); // 右转
    } else {
      turnl(-angleDiff); // 左转
    }
    delay(2000); // 转向后暂停
  }
  // 方向正确且距离足够时前进
  else if (distance > MIN_DISTANCE) {
    forward(distance);
    delay(5000); // 前进后暂停
  }
}

// =============== 位置计算函数 ===============
float convertToDegrees(String raw, String dir) {
  // 将原始格式(ddmm.mmmm)转换为十进制度
  if(raw.length() < 4) return 0.0;

  // 已知限制：这里固定取两位度数，不能正确解析三位经度；保留原始逻辑供后续修正。
  String degPart = raw.substring(0, 2);
  String minPart = raw.substring(2);
  float degrees = degPart.toFloat();
  float minutes = minPart.toFloat();
  float result = degrees + minutes / 60.0;

  if(dir == "S" || dir == "W") result = -result;
  return result;
}

float calculateBearing(float lat1, float lon1, float lat2, float lon2) {
  // 计算从位置1到位置2的方位角
  lat1 = lat1 * PI / 180.0;
  lon1 = lon1 * PI / 180.0;
  lat2 = lat2 * PI / 180.0;
  lon2 = lon2 * PI / 180.0;

  float y = sin(lon2 - lon1) * cos(lat2);
  float x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(lon2 - lon1);
  float bearing = atan2(y, x) * 180.0 / PI;

  if(bearing < 0) bearing += 360.0;
  return bearing;
}

float calculateDistance(float lat1, float lon1, float lat2, float lon2) {
  // 使用Haversine公式计算距离(米)
  const float R = 6371000; // 地球半径(米)
  lat1 = lat1 * PI / 180.0;
  lon1 = lon1 * PI / 180.0;
  lat2 = lat2 * PI / 180.0;
  lon2 = lon2 * PI / 180.0;

  float dlat = lat2 - lat1;
  float dlon = lon2 - lon1;

  float a = sin(dlat/2) * sin(dlat/2) +
            cos(lat1) * cos(lat2) *
            sin(dlon/2) * sin(dlon/2);
  float c = 2 * atan2(sqrt(a), sqrt(1-a));

  return R * c;
}

// =============== GPS处理函数 ===============
// TODO：补充 NMEA 校验和、完整字段校验、定位超时与缓冲区长度限制。
void processGPS() {
  static String buffer;

  while (ss.available()) {
    char c = ss.read();
    buffer += c;

    // 完整语句处理
    if (c == '\n') {
      if (buffer.startsWith("$GNGGA") || buffer.startsWith("$GPGGA")) {
        String parts[15];
        int count = 0;
        int lastIndex = 0;

        // 分割逗号分隔的值
        for (int i = 0; i < buffer.length(); i++) {
          if (buffer[i] == ',' || buffer[i] == '*') {
            parts[count++] = buffer.substring(lastIndex, i);
            lastIndex = i + 1;
            if (count >= 14) break;
          }
        }

        // 检查定位状态 (第6个字段)
        if (parts[6] != "0") {
          currentLat = convertToDegrees(parts[2], parts[3]);
          currentLon = convertToDegrees(parts[4], parts[5]);
        }
      }
      buffer = "";
    }
  }
}

// =============== 磁力计处理函数 ===============
void processMagnetometer() {
  static uint32_t lastSample = 0;
  if(millis() - lastSample < 20) return;
  lastSample = millis();

  sBmm150MagData_t raw = bmm150.getGeomagneticData();

  // 填充缓冲区
  if(bufferIndex < SAMPLE_SIZE) {
    rawXBuffer[bufferIndex] = raw.x;
    rawYBuffer[bufferIndex] = raw.y;
    bufferIndex++;
  } else {
    // 排序滤波
    sortBuffer(rawXBuffer, SAMPLE_SIZE);
    sortBuffer(rawYBuffer, SAMPLE_SIZE);

    // 取中值
    float medX = rawXBuffer[SAMPLE_SIZE/2];
    float medY = rawYBuffer[SAMPLE_SIZE/2];

    // 草稿仅计算平面磁场角度，未实现校准与倾斜补偿；航向准确性未验证。
    float heading = atan2(medY, medX) * 180 / PI;
    if(heading < 0) heading += 360;

    currentHeading = heading;
    bufferIndex = 0;
  }
}

void sortBuffer(float *buf, uint8_t size) {
  // 简单冒泡排序
  for(uint8_t i = 0; i < size-1; i++) {
    for(uint8_t j = i+1; j < size; j++) {
      if(buf[i] > buf[j]) {
        float temp = buf[i];
        buf[i] = buf[j];
        buf[j] = temp;
      }
    }
  }
}
