/*
 * 天梁计划 · 开源整理说明
 * 状态：原目录标记成功，未在本次复验。
 * 本次整理未进行 Arduino 编译、硬件联调或实机飞行验证。
 * Mega2560 Serial1 接收GPS，GPS9600/调试115200；模块成功不代表综合导航成功。
 * 详细限制见 docs/VALIDATION.md 与 docs/SETUP.md。
 */

/*
  NEO-7M GPS 模块读取示例 (Arduino Mega2560 Pro)
  连接方式：
    GPS模块 TX  ->  Mega2560 Pro 的 RX1 (引脚19)
    GPS模块 RX  ->  可不接 (如需配置可接 TX1 引脚18，但本示例仅读取)
    GPS模块 VCC ->  5V
    GPS模块 GND ->  GND

  输出：通过串口监视器(Serial)打印经纬度，格式为 "纬度: XX.XXXX°N/S, 经度: YYY.YYYY°E/W"
  若未定位，则提示 "定位中..."
*/

// 定义使用的GPS串口
#define GPSSerial Serial1

void setup() {
  // 初始化与PC通信的串口
  Serial.begin(9600);
  // 初始化与GPS模块通信的串口（默认波特率9600）
  GPSSerial.begin(9600);

  Serial.println("NEO-7M GPS 初始化完成，等待定位...");
}

void loop() {
  // 从GPS串口读取一行数据（以换行符结尾）
  if (GPSSerial.available()) {
    String sentence = GPSSerial.readStringUntil('\n');
    // 如果句子以$GPRMC开头，则解析经纬度
    if (sentence.startsWith("$GPRMC")) {
      parseRMC(sentence);
    }
  }
  // 适当延时，避免过于频繁读取
  delay(100);
}

// 解析$GPRMC语句，提取并打印经纬度
void parseRMC(String rmc) {
  // 分割字符串
  int commaIndex[12]; // 存储逗号位置，最多12个字段
  int commaCount = 0;

  // 查找所有逗号的位置
  for (int i = 0; i < rmc.length(); i++) {
    if (rmc.charAt(i) == ',') {
      commaIndex[commaCount++] = i;
      if (commaCount >= 12) break;
    }
  }

  // 如果逗号数量不足，说明数据异常
  if (commaCount < 11) return;

  // 提取状态字段（字段2，位于第一个逗号和第二个逗号之间）
  String status = rmc.substring(commaIndex[1] + 1, commaIndex[2]);

  // 只有状态为'A'（有效定位）时才解析
  if (status == "A") {
    // 纬度（字段3）
    String latStr = rmc.substring(commaIndex[2] + 1, commaIndex[3]);
    // 纬度方向（字段4）
    String latDir = rmc.substring(commaIndex[3] + 1, commaIndex[4]);
    // 经度（字段5）
    String lonStr = rmc.substring(commaIndex[4] + 1, commaIndex[5]);
    // 经度方向（字段6）
    String lonDir = rmc.substring(commaIndex[5] + 1, commaIndex[6]);

    // 将度分格式转换为十进制度数
    float latitude = convertNMEAToDecimal(latStr, latDir);
    float longitude = convertNMEAToDecimal(lonStr, lonDir);

    // 输出到串口监视器
    Serial.print("纬度: ");
    Serial.print(latitude, 6);
    Serial.print("°");
    Serial.print(latDir);
    Serial.print(", 经度: ");
    Serial.print(longitude, 6);
    Serial.print("°");
    Serial.println(lonDir);
  } else {
    // 状态为'V'，定位无效
    Serial.println("定位中...");
  }
}

// 将NMEA格式的度分字符串转换为十进制度数
// 输入格式：纬度 ddmm.mmmm，经度 dddmm.mmmm
// 方向：N/S/E/W
float convertNMEAToDecimal(String nmeaCoord, String dir) {
  // 查找小数点的位置，确定度与分的分界
  int dotIndex = nmeaCoord.indexOf('.');
  if (dotIndex < 0) return 0.0;

  // 纬度：度占2位，经度：度占3位
  int degreeDigits = (dir == "N" || dir == "S") ? 2 : 3;

  // 提取度部分（小数点前的前degreeDigits位）
  String degreeStr = nmeaCoord.substring(0, degreeDigits);
  // 提取分部分（小数点后以及之前的剩余部分）
  String minuteStr = nmeaCoord.substring(degreeDigits);

  float degree = degreeStr.toFloat();
  float minute = minuteStr.toFloat();

  // 转换为十进制度
  float decimal = degree + minute / 60.0;

  // 根据方向确定正负：南纬为负，西经为负
  if (dir == "S" || dir == "W") {
    decimal = -decimal;
  }

  return decimal;
}
