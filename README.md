**项目状态与安全声明**

本项目为本科期间完成的历史性工程实验原型，目前已停止主动开发与维护。

项目未经完整的实机飞行、安全性、可靠性及医疗应用验证，仅供学习、科研交流与技术参考，不得直接用于实际医疗救援或其他涉及人身安全的场景。

任何基于本项目的实际应用，均应由具备相应专业资质的团队独立完成安全评估、工程验证及合规审查。
# 天梁计划 · Tianliang

无人机控制、定位导航与远程坐标下发的 Arduino / ESP32 实验项目。

本仓库整理了开发过程中的模块实验、综合方案和网页服务原型，供学习、复现与后续改进使用。“天梁”取自南斗天梁星，寄托福寿与康宁的寓意。

> **综合代码尚未经过试验。** `firmware/integrated/` 中的代码尚未完成硬件联调或实机飞行验证，其中存在占位接口和已知逻辑问题。它们用于展示设计思路，不能作为已经验证可用的自动飞行程序。
>
> 历史目录中的“成功”“最终代码”保留了当时的命名含义，不代表整个系统验证通过。部分 PWM / SBUS 示例会在上电后直接输出动作序列，首次验证应在拆桨台架上进行。

## 项目内容

| 部分 | 内容 | 当前状态 |
| --- | --- | --- |
| 模块实验 | GPS、BMM150 磁力计、PWM / SBUS、nRF24L01、ESP8266 AT 通讯 | 部分原目录标记成功；本次未复验 |
| 综合方案 | GPS + 磁力计导航；Mega2560 + GPS + MPU6050 + Wi-Fi 坐标接收 | **未试验 / 未验证草稿** |
| 网页原型 | Flask 网页接收两个数，经 TCP 转发给 ESP8266 | 已进行本地软件烟雾检查；未验证硬件链路 |
| 历史草稿 | 初始化、固定动作序列、巡航方案和失败实验 | 保留历史状态，供参考 |

模块实验的结果不能自动推导为综合系统可用；本次整理未进行 Arduino 编译或飞行测试。具体软件检查记录见 [RELEASE_CHECKS.md](github-release/docs/RELEASE_CHECKS.md)。

## 目录结构

```text
.
├── firmware/
│   ├── integrated/              # 综合草稿：重点阅读验证状态
│   │   ├── compass_gps/
│   │   ├── mega2560_wifi/
│   │   └── mega2560_wifi_board2/
│   ├── modules/                 # 独立模块示例
│   └── archive/                 # 历史实验，保留原始目录标签
├── web/
│   ├── app.py                   # HTTP 3000 / TCP 3002 原型
│   ├── templates/index.html
│   └── requirements.txt
├── docs/
│   ├── SETUP.md                 # 依赖、引脚与启动方法
│   ├── VALIDATION.md            # 验证边界、已知问题
│   ├── SOURCE_INDEX.md          # 每份源码的来源与状态
│   ├── UPLOAD.md                # 上传 GitHub 的步骤
│   └── RELEASE_CHECKS.md        # 本次检查结果与未验证范围
├── CONTRIBUTING.md
├── THIRD_PARTY_NOTICES.md
└── LICENSE
```

## 从哪里开始

1. 先读 [验证状态与已知问题](github-release/docs/VALIDATION.md)，再选择要复现的单个模块。
2. 按 [环境与接线说明](github-release/docs/SETUP.md) 安装依赖，核对开发板和实际引脚。
3. 用 Arduino IDE 打开对应目录中的同名 `.ino` 文件；每个目录都是独立 sketch。
4. 带网络配置的示例需要将同目录的 `secrets.example.h` 复制为 `secrets.h` 并填写本地参数。私人配置已经加入 `.gitignore`。

代码使用的开发板和传感器包括 Arduino Mega 2560 Pro、ESP32、ESP8266（AT 固件）、GPS、BMM150、MPU6050 和 nRF24L01。不同示例使用不同硬件组合，并非一份代码支持全部硬件。

网页原型可以独立在本机检查，不需要连接飞控。在仓库根目录运行：

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r web/requirements.txt
.\.venv\Scripts\python.exe web/app.py
```

打开 `http://127.0.0.1:3000`。未连接 ESP8266 时，发送操作会返回未连接提示。可信局域网联调方式见 [SETUP.md](github-release/docs/SETUP.md#网页与tcp原型)。

## 尚待完成

- 实现 GPS + 磁力计方案中的实际飞控接口，修正三位经度解析。
- 统一 `moto()` 的通道顺序、校准参数及输出语义。
- 完善定位失效处理、输入校验和姿态 / 高度控制。
- 记录开发板核心与 Arduino 库的版本，补充可复现的编译与台架测试结果。
- 完成网页 / TCP 链路的身份校验、坐标校验和连接管理，再评估后续部署。

## 许可与贡献

项目原创部分按 [MIT License](github-release/LICENSE) 开放。外部依赖、参考代码及其权利声明见 [第三方说明](github-release/THIRD_PARTY_NOTICES.md)。仓库不分发第三方库、飞控固件、参考 PDF 或比赛个人材料。

欢迎提交问题与改进。请在反馈中注明所用 sketch、开发板、依赖版本、复现步骤，以及测试是在软件、台架还是实机环境中进行，见 [贡献说明](github-release/CONTRIBUTING.md)。
