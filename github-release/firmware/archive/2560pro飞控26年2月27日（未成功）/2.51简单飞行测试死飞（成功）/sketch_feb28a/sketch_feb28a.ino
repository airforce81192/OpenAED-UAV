/*
 * 天梁计划 · 开源整理说明
 * 状态：历史实验，验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留开发历史，未在本次复验。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <Servo.h>  // 使用标准 Servo 库

// 创建伺服对象 - 5通道（原代码实际只有5个，若需要6个可自行添加）
Servo rollServo, pitchServo, throttleServo, yawServo, customServo;

// 引脚定义 - 改为 2560 Pro 可用的数字引脚（建议使用 PWM 引脚，如2~13）
#define ROLL_PIN     2   // 原18 → 2
#define PITCH_PIN    3   // 原19 → 3
#define THROTTLE_PIN 4   // 原23 → 4
#define YAW_PIN      5   // 原5  → 5
#define CUSTOM_PIN   6   // 原13 → 6

void setup() {
  Serial.begin(115200);   // 串口波特率保持不变

  // ESP32PWM::allocateTimer 在 AVR 上不需要，Servo 库会自动管理定时器

  // 附加伺服对象到引脚，设置脉宽范围 1000~2000μs（与原ESP32代码一致）
  rollServo.attach(ROLL_PIN, 1000, 2000);
  pitchServo.attach(PITCH_PIN, 1000, 2000);
  throttleServo.attach(THROTTLE_PIN, 1000, 2000);
  yawServo.attach(YAW_PIN, 1000, 2000);
  customServo.attach(CUSTOM_PIN, 1000, 2000);

  // 初始化通道值（完全保留原逻辑）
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
  //初始化结束
  //起飞代码
  moto(75, 96, 92, 65, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(1000);
  moto(75, 96, 92, 70, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(500);
  //执行层
  moto(80, 100, 112, 68, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(1700);//右转
  moto(80, 105, 92, 68, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(3000);//直行
  moto(80, 100, 112, 68, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(500);//右转
  moto(80, 105, 92, 68, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(2000);//直行
  //降落代码
  moto(90, 80, 92, 65, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(1000);
  moto(90, 85, 92, 63, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(500);
  moto(90, 90, 92, 0, 90);//格式: moto(临界值横滚左加右减91, 俯仰前加后减100, 方向92, 油门60,最后一个90别动初始化要为0)
  delay(1000);
  moto(0,0,0,0,0);
  while(1);
}

void loop() {


}

// 主控制函数（5通道版本，逻辑与原代码完全相同）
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
