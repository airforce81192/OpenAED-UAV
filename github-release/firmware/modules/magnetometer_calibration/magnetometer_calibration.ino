/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 串口发送c触发校准并写EEPROM；校准有效性需独立验证。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Wire.h>
#include "DFRobot_BMM150.h"
#include <EEPROM.h>
#include <math.h>

#define BAUDRATE 9600
#define CALIBRATION_SAMPLES 300
#define EEPROM_ADDR 0
#define SAMPLE_SIZE 20
#define FILTER_PERCENT 0.25

DFRobot_BMM150_I2C bmm150(&Wire, 0x13);
bool isCalibrated = false;
float minX, maxX, minY, maxY, offsetX, offsetY, scaleX, scaleY;

float rawXBuffer[SAMPLE_SIZE];
float rawYBuffer[SAMPLE_SIZE];
uint8_t bufferIndex = 0;

// 函数前置声明
void loadCalibrationParams();
void handleSerialCommand();
void processSensorData();
void sortBuffer(float *buf, uint8_t size);
void startCalibration();
void calculateCalibrationParams();

void setup() {
  Serial.begin(BAUDRATE);  // 修正宏定义名称
  Wire.begin();

  // I2C扫描调试
  Serial.println("扫描I2C设备...");
  byte error, address;
  for(address = 1; address < 127; address++ ) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("发现设备：0x");
      Serial.println(address, HEX);
    }
  }

  if(bmm150.begin() != BMM150_OK) {
    Serial.println("传感器初始化失败");
    while(1);
  }
  bmm150.setOperationMode(0x00);

  // 加载校准参数
  if(EEPROM.read(EEPROM_ADDR) != 0xFF) {
    loadCalibrationParams();  // 修正函数名称
  }
}

void loop() {
  handleSerialCommand();  // 修正函数名称

  static uint32_t lastSample = 0;
  if(millis() - lastSample < 10) return;
  lastSample = millis();

  sBmm150MagData_t raw = bmm150.getGeomagneticData();

  if(bufferIndex < SAMPLE_SIZE) {
    rawXBuffer[bufferIndex] = raw.x;
    rawYBuffer[bufferIndex] = raw.y;
    bufferIndex++;
  } else {
    processSensorData();
    bufferIndex = 0;
  }
}

void processSensorData() {
  sortBuffer(rawXBuffer, SAMPLE_SIZE);
  sortBuffer(rawYBuffer, SAMPLE_SIZE);

  uint8_t startIdx = SAMPLE_SIZE * FILTER_PERCENT;
  uint8_t endIdx = SAMPLE_SIZE * (1 - FILTER_PERCENT);
  uint8_t validCount = endIdx - startIdx;

  float avgX = 0, avgY = 0;
  for(uint8_t i=startIdx; i<endIdx; i++) {
    avgX += rawXBuffer[i];
    avgY += rawYBuffer[i];
  }
  avgX /= validCount;
  avgY /= validCount;

  float calibratedX = (avgX - offsetX) * scaleX;
  float calibratedY = (avgY - offsetY) * scaleY;

  if(fabs(calibratedX) + fabs(calibratedY) > 0.1) {
    float heading = atan2(calibratedY, calibratedX) * 180 / PI;
    heading += 180;               // 将0°从正X移至负X
    if(heading >= 360) heading -= 360;
    Serial.print("Heading:"); Serial.println(heading);
  }
}

void sortBuffer(float *buf, uint8_t size) {
  for(uint8_t i=0; i<size-1; i++) {
    for(uint8_t j=i+1; j<size; j++) {
      if(buf[i] > buf[j]) {
        float temp = buf[i];
        buf[i] = buf[j];
        buf[j] = temp;
      }
    }
  }
}

void loadCalibrationParams() {
  EEPROM.get(EEPROM_ADDR, minX);
  EEPROM.get(EEPROM_ADDR+sizeof(float), maxX);
  EEPROM.get(EEPROM_ADDR+2*sizeof(float), minY);
  EEPROM.get(EEPROM_ADDR+3*sizeof(float), maxY);
  calculateCalibrationParams();
  isCalibrated = true;
}

void handleSerialCommand() {
  if(Serial.available()){
    char cmd = Serial.read();
    if(cmd == 'c') startCalibration();
  }
}

// 校准函数
void startCalibration() {
  Serial.println("\n开始校准...");
  sBmm150MagData_t raw = bmm150.getGeomagneticData();
  minX = maxX = raw.x;
  minY = maxY = raw.y;

  for(int i=0; i<CALIBRATION_SAMPLES; i++){
    raw = bmm150.getGeomagneticData();

    minX = min(minX, raw.x);
    maxX = max(maxX, raw.x);
    minY = min(minY, raw.y);
    maxY = max(maxY, raw.y);

    if(i%50 == 0) Serial.print(".");
    delay(50);
  }

  if((maxX - minX) > 1.0 && (maxY - minY) > 1.0) {
    EEPROM.put(EEPROM_ADDR, minX);
    EEPROM.put(EEPROM_ADDR+sizeof(float), maxX);
    EEPROM.put(EEPROM_ADDR+2*sizeof(float), minY);
    EEPROM.put(EEPROM_ADDR+3*sizeof(float), maxY);
    calculateCalibrationParams();
    isCalibrated = true;
    Serial.println("\n校准成功！");
  } else {
    Serial.println("\n校准失败：运动范围不足");
  }
}

void calculateCalibrationParams() {
  offsetX = (maxX + minX) / 2.0;
  offsetY = (maxY + minY) / 2.0;
  scaleX = 1.0 / ((maxX - minX) / 2.0);
  scaleY = 1.0 / ((maxY - minY) / 2.0);

  scaleX = isnan(scaleX) ? 1.0 : scaleX;
  scaleY = isnan(scaleY) ? 1.0 : scaleY;
}
