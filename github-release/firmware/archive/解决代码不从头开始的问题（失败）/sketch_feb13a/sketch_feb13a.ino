/*
 * 天梁计划 · 开源整理说明
 * 状态：原目录标记失败。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * 保留开发历史，未在本次复验。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

void setup() {
  Serial.begin(115200);
  for (int i = 10; i >= 0; i--) {
    Serial.println(i);
    delay(1000);
  }
}
void loop() {}
