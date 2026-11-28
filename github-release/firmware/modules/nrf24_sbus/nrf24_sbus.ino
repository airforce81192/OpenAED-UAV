/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * SBUS打包循环仅处理部分通道，完整16通道输出未验证。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Arduino.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// ========== SBUS配置 ==========
#define RC_CHANNEL_MIN 1000
#define RC_CHANNEL_MAX 2000
#define SBUS_PACKET_LENGTH 25
#define SBUS_FRAME_HEADER 0x0F
#define SBUS_FRAME_FOOTER 0x00
#define SBUS_STATE_FAILSAFE 0x08
#define SBUS_STATE_SIGNALLOSS 0x04
#define SBUS_UPDATE_RATE 7 //ms

// ========== NRF24L01配置 ==========
struct Signal {
  byte roll;
  byte pitch;
  byte throttle;
  byte yaw;
  byte aux1;
  byte aux2;
};

Signal data;
const uint64_t pipeIn = 0xBBBBBBBBB;
RF24 radio(9, 10); // Uno专用引脚: CE=9, CSN=10

// 通道数据 (初始化值为中位)
int rcChannels[16] = {1500, 1500, 1000, 1500, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000};

// ========== SBUS数据包生成 ==========
void sbusPreparePacket(uint8_t packet[], int channels[], bool isSignalLoss, bool isFailsafe) {
  // 清空数据包
  memset(packet, 0, SBUS_PACKET_LENGTH);
  packet[0] = SBUS_FRAME_HEADER;

  // 将PWM值(1000-2000)转换为SBUS格式(0-2047)
  for (int i = 0; i < 16; i++) {
    uint16_t val = constrain(channels[i], RC_CHANNEL_MIN, RC_CHANNEL_MAX);
    uint16_t sbusVal = map(val, RC_CHANNEL_MIN, RC_CHANNEL_MAX, 0, 2047);

    // 位打包 (SBUS使用11位/通道)
    if (i < 11) {
      packet[1 + (i * 11) / 8] |= (sbusVal << ((i * 11) % 8)) & 0xFF;
      packet[2 + (i * 11) / 8] |= (sbusVal >> (8 - ((i * 11) % 8))) & 0xFF;
    }
  }

  // 标志位
  packet[23] = 0x00;
  if (isFailsafe) packet[23] |= SBUS_STATE_FAILSAFE;
  if (isSignalLoss) packet[23] |= SBUS_STATE_SIGNALLOSS;

  packet[24] = SBUS_FRAME_FOOTER;
}

// ========== 初始化 ==========
void setup() {
  // 初始化串口 (SBUS)
  Serial.begin(100000, SERIAL_8E2); // 注意波特率是100000

  // 初始化NRF24L01
  radio.begin();
  radio.openReadingPipe(1, pipeIn);
  radio.setDataRate(RF24_250KBPS); // 降低速率提高稳定性
  radio.startListening();

  // 初始化通道数据
  memset(&data, 0, sizeof(Signal));
  data.roll = 127;
  data.pitch = 127;
  data.yaw = 127;
}

// ========== 主循环 ==========
uint8_t sbusPacket[SBUS_PACKET_LENGTH];
uint32_t lastRecvTime = 0;
bool signalLoss = false;

void loop() {
  // 接收NRF24数据
  if (radio.available()) {
    radio.read(&data, sizeof(Signal));
    lastRecvTime = millis();

    // 更新通道数据 (映射到1000-2000)
    rcChannels[0] = map(data.roll, 0, 255, 1000, 2000);     // 副翼
    rcChannels[1] = map(data.pitch, 0, 255, 1000, 2000);    // 升降
    rcChannels[2] = map(data.throttle, 0, 255, 1000, 2000); // 油门
    rcChannels[3] = map(data.yaw, 0, 255, 1000, 2000);      // 方向
    rcChannels[4] = data.aux1 > 128 ? 2000 : 1000;          // AUX1
    rcChannels[5] = data.aux2 > 128 ? 2000 : 1000;          // AUX2
  }

  // 信号丢失检测
  if (millis() - lastRecvTime > 1000) {
    signalLoss = true;
    rcChannels[2] = 1000; // 故障保护：油门最低
  } else {
    signalLoss = false;
  }

  // 定时发送SBUS
  static uint32_t sbusTime = 0;
  if (millis() >= sbusTime) {
    sbusPreparePacket(sbusPacket, rcChannels, signalLoss, false);
    Serial.write(sbusPacket, SBUS_PACKET_LENGTH);
    sbusTime = millis() + SBUS_UPDATE_RATE;
  }
}
