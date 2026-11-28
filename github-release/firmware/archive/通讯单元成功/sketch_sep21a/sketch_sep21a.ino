/*
 * 天梁计划 · 开源整理说明
 * 状态：历史实验，验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 原父目录标记成功；未在本次复验，不作为综合系统验证结论。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Servo.h>

// 创建Servo对象
Servo ch1, ch2, ch3, ch4;

// PWM参数 - 标准RC参数
const int PWM_MIN = 1000;  // 最小PWM脉宽(微秒)
const int PWM_MID = 1500;  // 中位PWM脉宽(微秒)
const int PWM_MAX = 2000;  // 最大PWM脉宽(微秒)

// 通道值存储 (0-180对应1000-2000μs)
int channel_values[4] = {90, 90, 0, 90}; // 初始值: 横滚中, 俯仰中, 油门最低, 偏航中

void setup() {
  // 初始化用于调试的串口
  Serial.begin(115200);

  // 附加Servo对象到引脚，明确指定脉宽范围
  ch1.attach(3, 1000, 2000);   // 引脚, 最小μs, 最大μs
  ch2.attach(5, 1000, 2000);
  ch3.attach(6, 1000, 2000);
  ch4.attach(9, 1000, 2000);

  // 初始化所有通道
  updateAllChannels();

  Serial.println("PWM信号生成器初始化完成");
  Serial.println("通道1:横滚, 通道2:俯仰, 通道3:油门, 通道4:偏航");
}

void loop() {
  // 示例1：从电位器读取值控制通道
  int potValue1 = analogRead(A0); // 读取A0引脚上的电位器值
  channel_values[1] = map(potValue1, 0, 1023, 0, 180); // 控制俯仰

  int potValue2 = analogRead(A1); // 读取A1引脚上的电位器值
  channel_values[3] = map(potValue2, 0, 1023, 0, 180); // 控制偏航

  // 示例2：添加一些自动控制逻辑
  static unsigned long lastTime = 0;
  if(millis() - lastTime > 1000) { // 每秒变化一次
    lastTime = millis();

    // 让横滚通道左右摆动（示例）
    static bool rollLeft = true;
    channel_values[0] = rollLeft ? 70 : 110; // 左右摆动
    rollLeft = !rollLeft;
  }

  // 更新所有通道
  updateAllChannels();

  // 调试信息
  Serial.print("CH1:");
  Serial.print(map(channel_values[0], 0, 180, 1000, 2000));
  Serial.print(" CH2:");
  Serial.print(map(channel_values[1], 0, 180, 1000, 2000));
  Serial.print(" CH3:");
  Serial.print(map(channel_values[2], 0, 180, 1000, 2000));
  Serial.print(" CH4:");
  Serial.println(map(channel_values[3], 0, 180, 1000, 2000));

  delay(20); // 标准RC更新率是50Hz(20ms)
}

// 更新所有通道
void updateAllChannels() {
  ch1.write(channel_values[0]);
  ch2.write(channel_values[1]);
  ch3.write(channel_values[2]);
  ch4.write(channel_values[3]);
}
