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

### 踩过的坑

1. **TRIG 高电平写成 1000 μs，读数忽大忽小**。手册要求 10 μs。拉高太久时，回声在 `pulseIn` 开始监听前就已经回来了一部分，只量到半截脉冲。用"一次只改一个变量"的对比实验定位到了原因。
2. **测距写在 `setup()` 里，读数一直是 0**。setup 只执行一次，"发声"和"听回声"必须都放在 `loop()` 里每圈执行。
3. **只亮一个灯**：新增引脚忘了写 `pinMode(..., OUTPUT)`。
4. **`=` 和 `==`**：条件里写成 `distance=10` 会把距离赋值成 10，小车会永远在转圈。比较要用 `==`。
5. **区间边界**：`10 < distance && distance < 20` 会漏掉正好等于 10 的情况。利用 else if 的顺序，化简成 `distance < 20`，既没有漏洞，也更简洁。
6. **单位换算**：公式系数一开始多写了一个 0（0.0017），结果小了 10 倍。

## v0.2 WiFi + MQTT 远程控制（2026-12）

▶ **在线运行**：[Wokwi 仿真](在这里填 v0.2 的 Wokwi 链接)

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

### 踩过的坑

1. **Wokwi 一直连不上 WiFi**：`WiFi.begin("Wokwi-GUEST", "", 6)` 加上信道 6 会快很多；偶尔卡住时停止再重新运行。
2. **while 条件写成两个常量比较**（`WL_CONNECTED != 3`），结果永远不变。应该比较函数的返回值：`WiFi.status() != WL_CONNECTED`。
3. **subscribe 写在连接之前**，订阅失败。必须先 `client.connect()` 成功再订阅。
4. **启动时自己冒出一条 go**：之前在网页端发消息时勾了 Retain，broker 把它存成"保留消息"，小车每次一订阅就先收到。用空消息 + Retain 清除。实物上这会让小车一通电就往前冲。
5. **6 个 LED 全不亮**：GPIO 接到了 LED 的 C（阴极）。LED 只能从 A 流向 C，A 要接 GPIO。查 diagram.json 里的连线才定位到。
6. **拼字符串时 cmd 变成 "103111"**：漏了 `(char)`，字节被当成数字接上去了。
7. **Python 报 `No module named 'paho.mqtt.clients'`**：多打了一个 s。看清报错里找不到的是哪一级模块，能区分是"没装库"还是"拼错了"。
8. **Python 程序运行了但没有任何输出**：主程序几行被缩进进了 `on_message` 函数里，只定义没调用。
9. **加了发送指令却没反应**：`loop_forever()` 会一直阻塞，后面的代码永远轮不到。改成 `loop_start()` 在后台收消息。
10. **Wokwi 标签页切到后台，仿真会暂停**，消息就断了。要和其他窗口并排放。
11. **忘了保存直接退出**，pinMode 丢了，距离一直是 0。改完随手 Ctrl+S。

## 路线图

- [x] v0.1 Wokwi 仿真避障
- [x] v0.2 WiFi + MQTT 远程控制（Python ⇄ ESP32 双向通信）
- [ ] v0.3 遥控 + 自动避障：遥控前进时，前方太近自动减速或停车
- [ ] v0.4 Python FastAPI 网页控制台：按钮控制，实时显示距离
- [ ] v0.5 实物小车（ESP32-S3 + TB6612 + N20 电机）
- [ ] v0.6 霍尔编码器 + PID 闭环：走直线、定速
- [ ] v0.7 树莓派 + 摄像头，OpenCV / YOLO 视觉
- [ ] v0.8 接入大模型，语音交互，AI 通过 MQTT 发指令控制小车
- [ ] v1.0 自己画 PCB；进阶 ROS2 + SLAM
