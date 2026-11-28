# 源码索引与验证状态

下表记录整理来源和历史标记。本次未编译或试飞固件；目录名称中的成功/最终不等于系统已经通过验证。

每个 `.ino` 位于同名目录中，可以作为独立 Arduino sketch 打开；不要将多个实验合并到同一 sketch。

| 发布路径 | 原始相对路径 | 状态 | 说明 |
| --- | --- | --- | --- |
| [firmware/integrated/compass_gps/compass_gps.ino](../firmware/integrated/compass_gps/compass_gps.ino) | `综合代码/lcd/lcd.ino` | 未试验的综合草稿 | high/forward/turnr/turnl 为占位接口；GPS 经度解析存在已知限制。 |
| [firmware/integrated/mega2560_wifi/mega2560_wifi.ino](../firmware/integrated/mega2560_wifi/mega2560_wifi.ino) | `2560pro飞控26年2月27日（未成功）/0（最终代码）加入wifi模块/sketch_mar03a/sketch_mar03a.ino` | 未验证的综合草稿 | 历史名称含“最终代码”，不表示测试通过；含上电动作序列及通道参数顺序不一致问题。 |
| [firmware/integrated/mega2560_wifi_board2/mega2560_wifi_board2.ino](../firmware/integrated/mega2560_wifi_board2/mega2560_wifi_board2.ino) | `2560pro飞控26年2月27日（未成功）/0（最终代码）加入wifi模块/第二块板子/sketch_mar03a/sketch_mar03a.ino` | 未验证的综合草稿 | 历史名称含“最终代码”，不表示测试通过；含上电动作序列及通道参数顺序不一致问题。 |
| [firmware/modules/gps_raw/gps_raw.ino](../firmware/modules/gps_raw/gps_raw.ino) | `gps/gps.ino` | 验证状态未确认 | 使用 SoftwareSerial(13,12)，GPS 与调试串口均为115200。 |
| [firmware/modules/gps_hdop/gps_hdop.ino](../firmware/modules/gps_hdop/gps_hdop.ino) | `gpsa/gpsa.ino` | 验证状态未确认 | SoftwareSerial(19,18) 与目标开发板的兼容性需核对；HDOP文字评级不是实测精度结论。 |
| [firmware/modules/gps_tinygps/gps_tinygps.ino](../firmware/modules/gps_tinygps/gps_tinygps.ino) | `2560pro飞控26年2月27日（未成功）/gps模块测试（成功）/sketch_mar11a/sketch_mar11a.ino` | 原目录标记成功，未在本次复验 | Mega2560 Serial1 接收GPS，GPS9600/调试115200；模块成功不代表综合导航成功。 |
| [firmware/modules/magnetometer_raw/magnetometer_raw.ino](../firmware/modules/magnetometer_raw/magnetometer_raw.ino) | `lp/lp.ino` | 验证状态未确认 | BMM150 I2C地址0x13，读取磁场原始数据。 |
| [firmware/modules/magnetometer_heading/magnetometer_heading.ino](../firmware/modules/magnetometer_heading/magnetometer_heading.ino) | `lp2.0/lp2.0.ino` | 验证状态未确认 | 仅计算平面磁场角度，未做倾斜补偿。 |
| [firmware/modules/magnetometer_calibration/magnetometer_calibration.ino](../firmware/modules/magnetometer_calibration/magnetometer_calibration.ino) | `lp2.1/lp2.1.ino` | 验证状态未确认 | 串口发送c触发校准并写EEPROM；校准有效性需独立验证。 |
| [firmware/modules/wifi_serial_bridge/wifi_serial_bridge.ino](../firmware/modules/wifi_serial_bridge/wifi_serial_bridge.ino) | `2560pro飞控26年2月27日（未成功）/wifi模块/sketch_mar03a/sketch_mar03a.ino` | 验证状态未确认 | SoftwareSerial(3,2)透传AT指令；代码运行在Arduino端，ESP8266需AT固件。 |
| [firmware/modules/wifi_coordinate_receiver/wifi_coordinate_receiver.ino](../firmware/modules/wifi_coordinate_receiver/wifi_coordinate_receiver.ino) | `2560pro飞控26年2月27日（未成功）/wifi模块/sketch_apr08a/sketch_apr08a.ino` | 验证状态未确认 | Mega2560 Serial3接ESP8266，接收两个数并打印；飞控调用仍为注释占位。 |
| [firmware/modules/esp32_pwm/esp32_pwm.ino](../firmware/modules/esp32_pwm/esp32_pwm.ino) | `通讯单元成功/esp32final/esp32final.ino` | 原父目录标记成功，未在本次复验 | 实际定义5个PWM输出，原注释称6通道；moto参数顺序见函数定义，部分示例顺序不一致。 |
| [firmware/modules/mega2560_pwm/mega2560_pwm.ino](../firmware/modules/mega2560_pwm/mega2560_pwm.ino) | `2560pro飞控26年2月27日（未成功）/2简单飞行测试（成功）/sketch_feb28a/sketch_feb28a.ino` | 原目录标记成功，未在本次复验 | 含固定PWM动作序列，上电即可输出；不代表具有姿态闭环或自动导航能力。 |
| [firmware/modules/nrf24_pwm_sbus/nrf24_pwm_sbus.ino](../firmware/modules/nrf24_pwm_sbus/nrf24_pwm_sbus.ino) | `ctrl/ctrl.ino` | 验证状态未确认 | nRF24L01接收、PWM与SBUS输出实验；SBUS接线及信号反相需要核对。 |
| [firmware/modules/nrf24_sbus/nrf24_sbus.ino](../firmware/modules/nrf24_sbus/nrf24_sbus.ino) | `控制模块/sketch_aug15a/sketch_aug15a.ino` | 验证状态未确认 | SBUS打包循环仅处理部分通道，完整16通道输出未验证。 |
| [firmware/modules/sbus_sequence/sbus_sequence.ino](../firmware/modules/sbus_sequence/sbus_sequence.ino) | `ctrl2/ctrl2.ino` | 验证状态未确认 | 固定SBUS动作序列；无实际遥控输入与飞行闭环。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/1初始化成功可以开始编写后续代码/sketch_feb27a/sketch_feb27a.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/1初始化成功可以开始编写后续代码/sketch_feb27a/sketch_feb27a.ino) | `2560pro飞控26年2月27日（未成功）/1初始化成功可以开始编写后续代码/sketch_feb27a/sketch_feb27a.ino` | 历史实验，验证状态未确认 | 保留开发历史，未在本次复验。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/2.51简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/2.51简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino) | `2560pro飞控26年2月27日（未成功）/2.51简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino` | 历史实验，验证状态未确认 | 保留开发历史，未在本次复验。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/2.5简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/2.5简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino) | `2560pro飞控26年2月27日（未成功）/2.5简单飞行测试死飞（成功）/sketch_feb28a/sketch_feb28a.ino` | 历史实验，验证状态未确认 | 保留开发历史，未在本次复验。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/2.9gps更稳健方案/lp2.1/lp2.1.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/2.9gps更稳健方案/lp2.1/lp2.1.ino) | `2560pro飞控26年2月27日（未成功）/2.9gps更稳健方案/lp2.1/lp2.1.ino` | 历史实验，验证状态未确认 | 保留开发历史，未在本次复验。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/3加入gps和加速度传感器模块（未成功）/sketch_mar11a/sketch_mar11a.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/3加入gps和加速度传感器模块（未成功）/sketch_mar11a/sketch_mar11a.ino) | `2560pro飞控26年2月27日（未成功）/3加入gps和加速度传感器模块（未成功）/sketch_mar11a/sketch_mar11a.ino` | 原子目录标记未成功 | 保留开发历史，未在本次复验。 |
| [firmware/archive/2560pro飞控26年2月27日（未成功）/4加速度传感器（未成功）/sketch_mar22a/sketch_mar22a.ino](../firmware/archive/2560pro飞控26年2月27日（未成功）/4加速度传感器（未成功）/sketch_mar22a/sketch_mar22a.ino) | `2560pro飞控26年2月27日（未成功）/4加速度传感器（未成功）/sketch_mar22a/sketch_mar22a.ino` | 原子目录标记未成功 | 保留开发历史，未在本次复验。 |
| [firmware/archive/通讯单元成功/esp32/esp32.ino](../firmware/archive/通讯单元成功/esp32/esp32.ino) | `通讯单元成功/esp32/esp32.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| [firmware/archive/通讯单元成功/first_test/first_test.ino](../firmware/archive/通讯单元成功/first_test/first_test.ino) | `通讯单元成功/first_test/first_test.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| [firmware/archive/通讯单元成功/secondtest/secondtest.ino](../firmware/archive/通讯单元成功/secondtest/secondtest.ino) | `通讯单元成功/secondtest/secondtest.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| 与 `firmware/modules/esp32_pwm/esp32_pwm.ino` 内容相同，未重复收录 | `通讯单元成功/sketch_oct19a/sketch_oct19a.ino` | 完全重复 | 按原文件字节SHA-256去重 |
| [firmware/archive/通讯单元成功/sketch_sep21a/sketch_sep21a.ino](../firmware/archive/通讯单元成功/sketch_sep21a/sketch_sep21a.ino) | `通讯单元成功/sketch_sep21a/sketch_sep21a.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| [firmware/archive/通讯单元成功/sketch_sep21b/sketch_sep21b.ino](../firmware/archive/通讯单元成功/sketch_sep21b/sketch_sep21b.ino) | `通讯单元成功/sketch_sep21b/sketch_sep21b.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| [firmware/archive/通讯单元成功/third/third.ino](../firmware/archive/通讯单元成功/third/third.ino) | `通讯单元成功/third/third.ino` | 历史实验，验证状态未确认 | 原父目录标记成功；未在本次复验，不作为综合系统验证结论。 |
| [firmware/archive/ctrl/sketch_aug14a/sketch_aug14a.ino](../firmware/archive/ctrl/sketch_aug14a/sketch_aug14a.ino) | `ctrl/sketch_aug14a/sketch_aug14a.ino` | 未完成的历史草稿 | sbusPreparePacket为空实现，不能据此产生有效SBUS控制帧。 |
| [firmware/archive/通讯库/firsttest/firsttest.ino](../firmware/archive/通讯库/firsttest/firsttest.ino) | `通讯库/firsttest/firsttest.ino` | 缺少依赖，无法按仓库现有内容复现 | 引用的MultiServoDroneESP32库未在原项目中找到，仅保留调用示例。 |
| [firmware/archive/解决代码不从头开始的问题（失败）/sketch_feb13a/sketch_feb13a.ino](../firmware/archive/解决代码不从头开始的问题（失败）/sketch_feb13a/sketch_feb13a.ino) | `解决代码不从头开始的问题（失败）/sketch_feb13a/sketch_feb13a.ino` | 原目录标记失败 | 保留开发历史，未在本次复验。 |
| [firmware/archive/mega2560_cruise_draft/mega2560_cruise_draft.ino](../firmware/archive/mega2560_cruise_draft/mega2560_cruise_draft.ino) | `2560pro飞控26年2月27日（未成功）/gemin巡航代码（未测试）/gemin.txt` | 原目录标记未测试 | 保留导航方案草稿；含固定PWM输出和GPS失效航位推算，不代表可用飞控。 |

网页源码取自比赛归档中的 `源程序/app.py` 和 `index.html`；公开版将页面放入 Flask 的 `templates/`，默认只监听本机，并将 TCP 线程移到脚本启动入口。其余转发逻辑保留原型实现。

未收录：比赛文档与报名材料、证件照片、音视频与剪辑缓存、压缩包、安装程序、第三方库源码和固件二进制、无关的机器人时钟实验、来源未确认的图片/PDF。原资料均留在本地。
