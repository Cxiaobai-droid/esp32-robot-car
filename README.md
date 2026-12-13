# esp32-robot-car

ESP32-S3 避障小车，从零自学。用散件自己设计电路、写代码，目标是一步步升级为具身智能机器人。

## v0.1 仿真避障（2026-12）

▶ **在线运行**：[Wokwi 仿真](https://wokwi.com/projects/482270617177411585)（打开后点绿色 ▶，再点超声波传感器拖动滑块改变距离）

还没拿到实物，先在 Wokwi 上完成了避障小车的全部逻辑。电机驱动 TB6612 的方向和调速引脚，暂时用 LED 代替。

### 行为逻辑

| 前方距离 | 动作 |
|---|---|
| < 10 cm | 后退 |
| 10 ~ 20 cm | 原地左转（半速） |
| > 20 cm | 前进（全速） |

### 引脚分配

| 功能 | ESP32-S3 引脚 |
|---|---|
| HC-SR04 TRIG | GPIO 5 |
| HC-SR04 ECHO | GPIO 6 |
| HC-SR04 VCC | 5V |
| TB6612 AIN1 / AIN2（左轮方向） | GPIO 2 / 15 |
| TB6612 BIN1 / BIN2（右轮方向） | GPIO 16 / 17 |
| TB6612 PWMA / PWMB（左/右轮速度） | GPIO 4 / 7 |

完整接线以 [`v0.1-sim/diagram.json`](v0.1-sim/diagram.json) 为准。

### 原理

- **超声波测距**：声速 v = 340 m/s = 0.034 cm/μs，声音走一个来回，所以 d = v·t / 2 = **0.017 × t**（t 单位 μs，d 单位 cm）
- **方向控制**：TB6612 内部是 H 桥。IN1=HIGH、IN2=LOW 为正转，反过来为反转
- **原地转向**：两轮同速反向，例如左轮后退、右轮前进就是原地左转
- **调速**：PWM 平均电压 V = D × V电源，`analogWrite` 的取值 0~255 对应占空比 D = 0~1

## v0.2 WiFi + MQTT 远程控制（2026-12）

▶ **在线运行**：[Wokwi 仿真](https://wokwi.com/projects/482719015333729281))

小车连上 WiFi，通过 MQTT 和电脑双向通信：小车把超声波测到的距离发给电脑，电脑用 Python 把指令发给小车。电机仍然用 LED 代替。

### 系统结构

```
电脑 Python (paho-mqtt)  ⇄  MQTT broker (broker.hivemq.com)  ⇄  ESP32-S3 (PubSubClient)
```

| 主题 | 方向 | 内容 |
|---|---|---|
| `jackie/car/distance` | 小车 → 电脑 | 距离（cm），每 2 秒一次 |
| `jackie/car/cmd` | 电脑 → 小车 | 指令：go / back / left / right / stop |

### 指令

| 指令 | 动作 | 速度（PWM） |
|---|---|---|
| go | 两轮正转，前进 | 255（全速） |
| back | 两轮反转，后退 | 127（半速） |
| left | 左轮后退、右轮前进，原地左转 | 128 |
| right | 左轮前进、右轮后退，原地右转 | 128 |
| stop | 方向脚全部 LOW | 0 |
| 其他 | 串口打印 "Something is wrong" | 不变 |

### 引脚分配（v0.2 重新接线）

| 功能 | ESP32-S3 引脚 |
|---|---|
| HC-SR04 TRIG / ECHO | GPIO 5 / 6 |
| AIN1 / AIN2（左轮方向） | GPIO 1 / 2 |
| BIN1 / BIN2（右轮方向） | GPIO 42 / 41 |
| PWMA / PWMB（左/右轮速度） | GPIO 40 / 39 |

每个 LED 串一个 1kΩ 电阻到 GND。

### 怎么运行

1. 打开 Wokwi 链接，点绿色 ▶，等串口出现 `Client connected`
2. 电脑上安装库：`pip install paho-mqtt`
3. 运行 `python remote_control.py`，输入 go、left 等指令，回车发送
4. 看 Wokwi 里的 LED 和串口输出

注意：broker.hivemq.com 是公共服务器，任何人订阅同一个主题都能看到消息，不要发私人内容。

### 原理

- **MQTT 发布/订阅**：broker 像邮局，发消息的人只管往"主题"里投，订阅了这个主题的人都会收到。小车和电脑互相不需要知道对方的 IP
- **回调函数**：ESP32 用 `client.setCallback(callback)` 注册函数，收到消息时自动调用；Python 里对应 `client.on_message = on_message`
- **payload 是字节**：收到的消息是一串数字编码（g = 103，o = 111），要用 `(char)payload[i]` 逐个转成字符，拼成 String 再比较

## v0.3 遥控 + 自动避障（2026-12）

▶ **在线运行**：[Wokwi 仿真]([在这里填 v0.3 的 Wokwi 链接](https://wokwi.com/projects/483245939894222849))

在 v0.2 远程控制的基础上，让小车自己"看路"：遥控前进时，靠近障碍物会自动减速，太近就自动刹车，并通知电脑。

### 行为逻辑（只在 go 状态下生效）

| 前方距离 | 动作 |
|---|---|
| > 60 cm | 全速前进（PWM 255） |
| 20 ~ 60 cm | 减速到半速（PWM 127） |
| < 20 cm | 自动刹车，状态改为 stop，向 `jackie/car/status` 发送 "Auto stop : Obstacle" |

back、left、right、stop 时不干预。原地转向是用来躲开障碍物的，如果转向时也刹车，小车会被困在墙边。

### 新增主题

| 主题 | 方向 | 内容 |
|---|---|---|
| `jackie/car/status` | 小车 → 电脑 | 自动刹车等状态通知 |

Python 端用 `msg.topic` 区分收到的是距离还是状态。

### 设计要点

- **测量频率和发送频率分开**：loop 每 100 ms 测一次距离（超声波两次测量至少间隔约 60 ms），但用计数变量每 10 圈才 publish 一次距离，避免刷屏公共服务器。v0.2 每 2 秒才测一次，按 20 cm/s 的速度，两次测量之间小车会走 40 cm，来不及刹车。
- **避障判断放在 loop 里，不放在 callback 里**：callback 只在收到消息时执行。发一次 go 之后就没有新消息了，只有一直在转的 loop 能持续盯着前方。
- **用全局变量 state 记录"小车实际在做什么"**：callback 收到有效指令时更新它，loop 读取它来决定要不要避障。

## 路线图

- [x] v0.1 Wokwi 仿真避障
- [x] v0.2 WiFi + MQTT 远程控制（Python ⇄ ESP32 双向通信）
- [x] v0.3 遥控 + 自动避障：遥控前进时，靠近障碍物自动减速，太近自动刹车并通知电脑
- [ ] v0.4 Python FastAPI 网页控制台：按钮控制，实时显示距离
- [ ] v0.5 实物小车（ESP32-S3 + TB6612 + N20 电机）
- [ ] v0.6 霍尔编码器 + PID 闭环：走直线、定速
- [ ] v0.7 树莓派 + 摄像头，OpenCV / YOLO 视觉
- [ ] v0.8 接入大模型，语音交互，AI 通过 MQTT 发指令控制小车
- [ ] v1.0 自己画 PCB；进阶 ROS2 + SLAM
