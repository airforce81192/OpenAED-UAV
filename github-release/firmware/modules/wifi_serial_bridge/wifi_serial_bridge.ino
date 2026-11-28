/*
 * 天梁计划 · 开源整理说明
 * 状态：验证状态未确认。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * SoftwareSerial(3,2)透传AT指令；代码运行在Arduino端，ESP8266需AT固件。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

#include <SoftwareSerial.h>
SoftwareSerial mySerial(3, 2); // RX, TX 配置 3、2 为软串口
void setup()
{
  Serial.begin(9600);
  Serial.println("ESP8266 WIFI Test");
  while (!Serial) {
    ;
  }
  Serial.println("hardware serial!");
  mySerial.begin(9600);
  mySerial.println("software seria");
}
void loop()
{
  if (mySerial.available())
  {
    Serial.write(mySerial.read());
  }
  if (Serial.available()) {
    mySerial.write(Serial.read());
  }
}
