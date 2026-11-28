# 环境、接线与运行

以下信息按源码中的定义整理。原工程没有统一的硬件版本、Arduino 核心版本和依赖版本锁定记录；下表不是经过硬件验证的接线保证。示例中互相冲突的旧注释，以实际声明为核对起点。

## Arduino 环境与依赖

使用 Arduino IDE 打开单个 sketch，并选择与代码一致的开发板。`Serial1` / `Serial3` 版本需要具有对应硬件串口的开发板；不能直接当成 Uno 示例使用。

| sketch / 类别 | 源码引用的依赖 | 说明 |
| --- | --- | --- |
| `compass_gps`、`magnetometer_*` | `Wire`、`DFRobot_BMM150`；校准示例另用 `EEPROM` | 仓库未附带 `DFRobot_BMM150.h` 所属库，需要单独安装并确认 API 兼容 |
| `mega2560_wifi*` | `Wire`、`MPU6050_tockn`、`Servo` | 使用 Mega2560 硬件串口 |
| `gps_tinygps`、部分历史 GPS 草稿 | `TinyGPSPlus`（头文件 `TinyGPS++.h`） | GPS 解析与调试输出示例 |
| `gps_raw`、`gps_hdop`、`wifi_serial_bridge`、`compass_gps` | `SoftwareSerial` | 引脚支持与波特率依赖具体开发板 |
| `esp32_pwm` 与历史 ESP32 示例 | `ESP32Servo`、部分示例使用 `EEPROM` | 需要 ESP32 开发板支持；不是 AVR 的 `Servo` 库 |
| `nrf24_*` 与部分历史接收机 | `SPI`、`RF24`（头文件 `RF24.h` / `nRF24L01.h`）；部分使用 `Servo` | 核对发射端的数据结构、地址和速率 |
| `archive/通讯库/firsttest` | `ESP32Servo`、`MultiServoDroneESP32` | 原工程缺少 `MultiServoDroneESP32` 库，当前不能完整复现 |

`Wire`、`SPI`、`EEPROM` 等是否随核心提供，取决于所选开发板。未统一锁定 Arduino 依赖版本，当前没有经过验证的全仓库编译配置。

原工程中的 BMM150 裸驱动资料与 `DFRobot_BMM150` 不是同一个库，不能仅复制其文件来替代头文件依赖。详见 [第三方说明](../THIRD_PARTY_NOTICES.md)。

## 主要引脚与参数

这里的 RX / TX 均从运行 sketch 的主控视角描述。接线需交叉连接 TX / RX、共地，并按实际模块核对供电及逻辑电平。不能仅根据历史线材颜色确定接线。

| 示例 | 源码中的连接 / 参数 |
| --- | --- |
| `integrated/compass_gps` | BMM150：`Wire`、地址 `0x13`；GPS：`SoftwareSerial(4,3)`，RX=4 / TX=3；调试及 GPS 均9600 |
| `integrated/mega2560_wifi*` | Mega2560：GPS=`Serial1`、ESP8266=`Serial3`，均9600；MPU6050=`Wire`；PWM：roll=2、pitch=3、throttle=4、yaw=5、custom=6 |
| `modules/gps_tinygps` | Mega2560 `Serial1`，GPS9600；调试串口115200 |
| `modules/gps_raw` | `SoftwareSerial(13,12)`；GPS和调试串口115200；高波特率软串口稳定性未验证 |
| `modules/gps_hdop` | 实际声明 `SoftwareSerial(19,18)`，与旧注释RX=4/TX=3冲突；GPS和调试9600；所选开发板是否支持该软串口RX引脚需先核对 |
| `modules/magnetometer_*` | BMM150：`Wire`、地址 `0x13`；调试串口9600；校准版本发送字符 `c` 开始采样并写入EEPROM |
| `modules/wifi_serial_bridge` | `SoftwareSerial(3,2)`，RX=3/TX=2，9600；手动转发 AT 指令 |
| `modules/wifi_coordinate_receiver` | 实际使用 `Serial3`，9600；旧软串口声明已注释；接收两个逗号分隔的数后打印 |
| `modules/esp32_pwm` | roll=18、pitch=19、throttle=23、yaw=5、custom=13；调试115200；实际定义5个输出 |
| `modules/nrf24_pwm_sbus` | nRF24L01 CE=7/CSN=8；PWM=2/3/4/5/6/9；SBUS=`Serial`，100000/8E2 |
| `modules/nrf24_sbus` | nRF24L01 CE=9/CSN=10；SBUS=`Serial`，100000/8E2 |

Mega2560 的 `Serial1` 使用 RX1/TX1，`Serial3` 使用 RX3/TX3，具体板子的标识与引出位置需现场核对。SBUS 的串口格式不等于电气连接已经满足要求，信号反相和所接飞控输入方式仍需确认。

## 网络配置

三个 sketch 使用独立的配置文件：

- `firmware/integrated/mega2560_wifi/secrets.example.h`
- `firmware/integrated/mega2560_wifi_board2/secrets.example.h`
- `firmware/modules/wifi_coordinate_receiver/secrets.example.h`

在使用的 sketch 目录中复制一份为 `secrets.h`，填写 `SERVER_IP`、`SERVER_PORT`、`WIFI_SSID` 和 `WIFI_PASS`。模板中的服务器地址是占位值，需要替换为测试电脑在可信局域网中的地址。不要把私人配置或串口完整日志提交到仓库；AT 调试日志可能包含连接密码。

这些代码运行在 Arduino 主控上。ESP8266 作为 AT 通讯模块使用，并不是将上述 `.ino` 烧录到 ESP8266 上。

## 网页与TCP原型

软件链路按现有源码设计为：

```text
浏览器 → HTTP POST /send → Flask → TCP连接 → ESP8266 AT透传 → Arduino串口
```

HTTP 页面端口为3000，TCP端口为3002。页面发送 `num1` / `num2` 两个数字；服务端转发的行格式为：

```text
num1,num2\n
```

其中 `\n` 表示实际换行。综合草稿将第一个数解释为纬度、第二个数解释为经度；该接收与飞行流程尚未验证。默认页面上的数字只用于软件示例，不能直接作为飞行目标使用。

在仓库根目录运行：

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r web/requirements.txt
.\.venv\Scripts\python.exe web/app.py
```

访问 `http://127.0.0.1:3000`。默认 HTTP 与 TCP 都只监听本机地址；没有 ESP8266 / 模拟 TCP 客户端时，`/send` 返回503是预期行为。

需要在可信局域网内连接 ESP8266 时，在同一个 PowerShell 窗口里设置电脑实际的局域网地址，然后启动：

```powershell
# 将占位值换成测试电脑的局域网IP，与 secrets.h 的 SERVER_IP 一致。
$env:TIANLIANG_BIND_HOST = 'YOUR_COMPUTER_LAN_IP'
.\.venv\Scripts\python.exe web/app.py
```

只允许测试设备访问所需端口。服务原型尚无身份认证、坐标范围校验和多设备隔离，不能直接部署到公网。

`web/.env.example` 只是配置参考，程序不会自动读取 `.env` 文件。请使用 `python web/app.py` 启动；单独使用 `flask run` 或 WSGI 导入不会启动 TCP 线程。

本次只记录软件检查环境：Python 3.13.9 / Flask 3.1.2。没有据此确认其他环境兼容性或硬件链路可用性。
