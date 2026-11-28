/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 固定SBUS动作序列；无实际遥控输入与飞行闭环。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Arduino.h>

#define RC_CHANNEL_MIN 1000
#define RC_CHANNEL_MAX 2000
#define SBUS_MIN_OFFSET 173
#define SBUS_MID_OFFSET 992
#define SBUS_MAX_OFFSET 1811
#define SBUS_CHANNEL_NUMBER 16
#define SBUS_PACKET_LENGTH 25
#define SBUS_FRAME_HEADER 0x0f
#define SBUS_FRAME_FOOTER 0x00
#define SBUS_STATE_FAILSAFE 0x08
#define SBUS_STATE_SIGNALLOSS 0x04
#define SBUS_UPDATE_RATE 4 //ms

// 通道数据数组
int rcChannels[SBUS_CHANNEL_NUMBER] = {1500, 1500, 1000, 1500, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000, 1000};

// 动作状态变量
enum FlightState {
  NEUTRAL,
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT,
  ROTATE_CW,
  ROTATE_CCW,
  ASCEND,
  DESCEND
};

FlightState currentState = NEUTRAL;
unsigned long stateStartTime = 0;
const unsigned long STATE_DURATION = 3000; // 每个状态持续3秒

void sbusPreparePacket(uint8_t packet[], int channels[], bool isSignalLoss, bool isFailsafe) {
  // 初始化数据包
  for (int i = 0; i < SBUS_PACKET_LENGTH; i++) {
    packet[i] = 0;
  }

  // 帧头
  packet[0] = SBUS_FRAME_HEADER;

  // 编码16个通道数据到SBUS格式
  for (int i = 0; i < 16; i++) {
    // 限制通道值在SBUS范围内
    int channelValue = constrain(channels[i], RC_CHANNEL_MIN, RC_CHANNEL_MAX);

    // 映射到SBUS范围
    int sbusValue = map(channelValue, RC_CHANNEL_MIN, RC_CHANNEL_MAX, 0, 2047);

    // 将11位通道数据编码到数据包
    int byteIndex = 1 + (i * 11) / 8;
    int bitIndex = (i * 11) % 8;

    packet[byteIndex] |= (sbusValue << bitIndex) & 0xFF;

    if (bitIndex > 2) {
      packet[byteIndex + 1] |= (sbusValue >> (8 - bitIndex)) & 0x7F;
    }

    if (bitIndex > 5) {
      packet[byteIndex + 2] |= (sbusValue >> (16 - bitIndex)) & 0x03;
    }
  }

  // 设置状态位
  packet[23] = 0x00;
  if (isSignalLoss) {
    packet[23] |= SBUS_STATE_SIGNALLOSS;
  }
  if (isFailsafe) {
    packet[23] |= SBUS_STATE_FAILSAFE;
  }

  // 帧尾
  packet[24] = SBUS_FRAME_FOOTER;
}

uint8_t sbusPacket[SBUS_PACKET_LENGTH];
uint32_t sbusTime = 0;

// ========== 无人机控制函数 ==========

// 设置油门（上下运动）
// 参数: throttle 0-255 (0=最低, 255=最高)
void setThrottle(byte throttle) {
  rcChannels[2] = map(throttle, 0, 255, RC_CHANNEL_MIN, RC_CHANNEL_MAX);
}

// 设置偏航（水平旋转）
// 参数: yaw -255-255 (-255=左转, 0=停止, 255=右转)
void setYaw(int yaw) {
  if(yaw == 0) {
    rcChannels[3] = (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2; // 中位
  } else if(yaw > 0) {
    rcChannels[3] = map(yaw, 1, 255, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 + 1, RC_CHANNEL_MAX);
  } else {
    rcChannels[3] = map(yaw, -255, -1, RC_CHANNEL_MIN, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 - 1);
  }
}

// 设置俯仰（前后运动）
// 参数: pitch -255-255 (-255=全速后退, 0=停止, 255=全速前进)
void setPitch(int pitch) {
  if(pitch == 0) {
    rcChannels[1] = (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2; // 中位
  } else if(pitch > 0) {
    rcChannels[1] = map(pitch, 1, 255, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 + 1, RC_CHANNEL_MAX);
  } else {
    rcChannels[1] = map(pitch, -255, -1, RC_CHANNEL_MIN, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 - 1);
  }
}

// 设置横滚（左右运动）
// 参数: roll -255-255 (-255=全速左滚, 0=停止, 255=全速右滚)
void setRoll(int roll) {
  if(roll == 0) {
    rcChannels[0] = (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2; // 中位
  } else if(roll > 0) {
    rcChannels[0] = map(roll, 1, 255, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 + 1, RC_CHANNEL_MAX);
  } else {
    rcChannels[0] = map(roll, -255, -1, RC_CHANNEL_MIN, (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2 - 1);
  }
}

// 设置所有通道到中立位置
void setNeutral() {
  for(int i = 0; i < 4; i++) {
    rcChannels[i] = (RC_CHANNEL_MIN + RC_CHANNEL_MAX) / 2;
  }
  rcChannels[2] = 1000; // 油门最低
}

// 执行特定动作
void executeState(FlightState state) {
  switch (state) {
    case NEUTRAL:
      setNeutral();
      break;

    case FORWARD:
      setThrottle(100);  // 中等油门
      setPitch(150);     // 中等速度前进
      setRoll(0);        // 停止左右运动
      setYaw(0);         // 停止旋转
      break;

    case BACKWARD:
      setThrottle(100);  // 中等油门
      setPitch(-150);    // 中等速度后退
      setRoll(0);        // 停止左右运动
      setYaw(0);         // 停止旋转
      break;

    case LEFT:
      setThrottle(100);  // 中等油门
      setPitch(0);       // 停止前后运动
      setRoll(-150);     // 中等速度左移
      setYaw(0);         // 停止旋转
      break;

    case RIGHT:
      setThrottle(100);  // 中等油门
      setPitch(0);       // 停止前后运动
      setRoll(150);      // 中等速度右移
      setYaw(0);         // 停止旋转
      break;

    case ROTATE_CW:
      setThrottle(100);  // 中等油门
      setPitch(0);       // 停止前后运动
      setRoll(0);        // 停止左右运动
      setYaw(150);       // 中等速度顺时针旋转
      break;

    case ROTATE_CCW:
      setThrottle(100);  // 中等油门
      setPitch(0);       // 停止前后运动
      setRoll(0);        // 停止左右运动
      setYaw(-150);      // 中等速度逆时针旋转
      break;

    case ASCEND:
      setThrottle(200);  // 高油门
      setPitch(0);       // 停止前后运动
      setRoll(0);        // 停止左右运动
      setYaw(0);         // 停止旋转
      break;

    case DESCEND:
      setThrottle(50);   // 低油门
      setPitch(0);       // 停止前后运动
      setRoll(0);        // 停止左右运动
      setYaw(0);         // 停止旋转
      break;
  }
}

// 发送SBUS数据包
void sendSBUS() {
  uint32_t currentMillis = millis();
  if (currentMillis > sbusTime) {
    sbusPreparePacket(sbusPacket, rcChannels, false, false);
    Serial.write(sbusPacket, SBUS_PACKET_LENGTH);
    sbusTime = currentMillis + SBUS_UPDATE_RATE;
  }
}

void setup() {
  Serial.begin(100000, SERIAL_8E2);

  // 初始状态设置为中立
  setNeutral();
  currentState = NEUTRAL;
  stateStartTime = millis();
}

void loop() {
  unsigned long now = millis();
  unsigned long stateElapsed = now - stateStartTime;

  // 检查是否需要切换到下一个状态
  if (stateElapsed > STATE_DURATION) {
    // 状态循环顺序
    switch (currentState) {
      case NEUTRAL:
        currentState = FORWARD;
        break;
      case FORWARD:
        currentState = BACKWARD;
        break;
      case BACKWARD:
        currentState = LEFT;
        break;
      case LEFT:
        currentState = RIGHT;
        break;
      case RIGHT:
        currentState = ROTATE_CW;
        break;
      case ROTATE_CW:
        currentState = ROTATE_CCW;
        break;
      case ROTATE_CCW:
        currentState = ASCEND;
        break;
      case ASCEND:
        currentState = DESCEND;
        break;
      case DESCEND:
        currentState = NEUTRAL;
        break;
    }
    stateStartTime = now;
  }

  // 执行当前状态的动作
  executeState(currentState);

  // 发送SBUS数据
  sendSBUS();
}
