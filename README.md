IoT Recruitment Project

1. 项目简介

本项目基于 STM32F103C8T6 和 ESP32 开发板，实现基础物联网设备控制、温湿度数据采集以及 Wi-Fi 网页交互功能。

项目通过 STM32 与 ESP32 之间的 UART 串口通信，实现控制指令和传感器数据的交互。

2. 项目功能

STM32 部分

* LED 灯控制
* 流水灯控制
* DHT11 温湿度数据采集
* USART 串口通信

ESP32 部分

* Wi-Fi 无线接入点
* WebServer 网页服务器
* 网页 LED 控制
* 温湿度数据显示
* 与 STM32 进行串口数据交互

3. 硬件平台

硬件	型号
主控芯片	STM32F103C8T6
Wi-Fi 模块	ESP32
温湿度传感器	DHT11
开发板	STM32 最小系统板

4. 软件开发环境

* Keil MDK-ARM
* STM32CubeMX
* Arduino IDE
* Visual Studio Code
* Git / GitHub

5. 项目目录结构

iot-recruitment-wzx/
│
├── round-1/
│   ├── STM32/
│   │   ├── led.light/
│   │   ├── liushuideng/
│   │   └── wifi+dht11/
│   │
│   └── ESP32/
│       ├── DHT11/
│       └── wifi2/
│
├── .gitignore
├── .gitattributes
└── README.md

6. 项目成果展示

后续在这里添加项目运行截图：

* STM32 LED 控制效果
* 流水灯运行效果
* DHT11 温湿度采集效果
* ESP32 网页控制界面
* 温湿度网页显示效果

7. 后续开发计划

* 完善 STM32 与 ESP32 串口通信
* 优化温湿度数据采集与显示
* 持续增加物联网控制功能
* 使用 Git 进行版本管理和项目迭代

⸻

Author: xishuitin
Repository: iot-recruitment-wzx