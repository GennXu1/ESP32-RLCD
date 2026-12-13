# ESP32 RLCD ST7305 驱动程序

基于ESP32-WROOM-32开发板驱动鱼鹰光电2.13寸反射式LCD屏幕（YDP213H001-V3）

## 硬件信息

- **屏幕型号**：YDP213H001-V3
- **制造商**：深圳市鹰光电科技（Osprey Optoelectronics）
- **尺寸**：2.13英寸
- **分辨率**：122×250像素
- **显示模式**：单色反射式TFT LCD
- **驱动IC**：ST7305（Sitronix）
- **接口**：4线SPI
- **工作电压**：3.3V（VCC / IOVCC / VCI 三路均需供电）
- **转接板**：24 引脚 0.5mm → 2.54mm 直插转接板

## 硬件连接

> ⚠️ **必须使用 24 引脚（0.5mm 转 2.54mm）转接板**。
> 仅引出 8 个引脚的转接板通常会漏接 **VCI（Pin 16）**，而 VCI 是 ST7305 电荷泵的模拟电源，缺少它屏幕会完全无显示。

### FPC 引脚定义（共 24 针）

| FPC Pin | 信号 | 说明 | 连接 |
|---------|------|------|------|
| 5  | VCC(I-O) | 数字电路电源 | 3.3V |
| 10 | LCD_RES  | 复位（低电平有效） | GPIO 4 |
| 11 | LCD_D/C  | 数据/命令选择 | GPIO 2 |
| 12 | LCD_CS   | 片选（低电平有效） | GPIO 5 |
| 13 | LCD_SCLK | SPI 时钟 | GPIO 18 |
| 14 | LCD_SDI  | SPI 数据（双向） | GPIO 23 |
| 15 | IOVCC    | 数字电源 | 3.3V |
| 16 | VCI      | **模拟电源（关键）** | 3.3V |
| 17 | GND      | 地 | GND |
| 18/20/21/22/24 | VGH/VIV/AVDD/VNV/VGL | 电荷泵输出，**不接** | — |
| 其余 | NC | 空脚 | — |

```
ESP32          转接板(FPC Pin)      功能
-----------    ----------------    ----------------
GPIO 18    →   13 LCD_SCLK         SPI时钟
GPIO 23    →   14 LCD_SDI          SPI数据（双向）
GPIO 5     →   12 LCD_CS           片选（低有效）
GPIO 2     →   11 LCD_D/C          数据/命令选择
GPIO 4     →   10 LCD_RES          复位（低有效）
3.3V       →   5  VCC
3.3V       →   15 IOVCC
3.3V       →   16 VCI              ← 最容易漏接
GND        →   17 GND
```

**下接式转接板注意**：若转接板丝印编号与 FPC 编号相反（转接板 1 = FPC 24），请按 `转接板编号 = 25 − FPC编号` 换算，即：
GND→8、VCI→9、IOVCC→10、SDI→11、SCLK→12、CS→13、D/C→14、RES→15、VCC→20。

## 开发环境

- **框架**：ESP-IDF v5.0+
- **开发板**：ESP32-WROOM-32
- **编程语言**：C

## 编译和烧录

### 1. 设置ESP-IDF环境

确保已安装ESP-IDF并设置环境变量：

```bash
# Windows (PowerShell)
. $env:IDF_PATH\export.ps1

# Linux/Mac
. $IDF_PATH/export.sh
```

### 2. 配置项目

```bash
idf.py set-target esp32
idf.py menuconfig
```

### 3. 编译项目

```bash
idf.py build
```

### 4. 烧录固件

将ESP32开发板连接到电脑，然后烧录：

```bash
idf.py -p COM3 flash monitor
```

（将`COM3`替换为你实际的串口号，Windows下如`COM3`，Linux下如`/dev/ttyUSB0`）

### 5. 查看输出

烧录完成后，串口监视器会显示测试日志：

```
I (xxx) MAIN: === ESP32 RLCD ST7305 Test Program ===
I (xxx) MAIN: Screen: YDP213H001-V3 (2.13 inch, 122x250)
I (xxx) MAIN: Driver IC: ST7305
I (xxx) ST7305: Initializing ST7305 LCD driver...
I (xxx) ST7305: Hardware reset complete
I (xxx) ST7305: Sending initialization sequence...
I (xxx) ST7305: ST7305 initialization complete!
I (xxx) MAIN: LCD initialized successfully!
I (xxx) MAIN: Clearing screen...
I (xxx) MAIN: === Test Round 1 ===
I (xxx) MAIN: Test 1: Full White
I (xxx) MAIN: Test 2: Full Black
...
```

## 测试内容

程序会循环执行以下测试图案：

1. **全白屏**：测试屏幕全亮
2. **全黑屏**：测试屏幕全暗
3. **棋盘格**：8×8像素方块交替显示
4. **灰阶渐变**：从左到右灰度递变
5. **垂直条纹**：4像素宽的垂直黑白条纹
6. **水平条纹**：4像素宽的水平黑白条纹
7. **边框**：10像素宽的屏幕边框
8. **网格**：10像素间隔的网格线
9. **文字显示**：显示测试文字信息

每个测试持续2秒，完整循环约20秒。

## 项目结构

```
esp32-rlcd/
├── CMakeLists.txt              # 顶层CMake配置
├── main/
│   ├── CMakeLists.txt          # 主组件构建配置
│   ├── main.c                  # 主程序入口
│   ├── st7305_driver.c         # ST7305驱动实现
│   ├── st7305_driver.h         # ST7305驱动接口
│   ├── lcd_display.c           # 显示功能实现
│   ├── lcd_display.h           # 显示功能接口
│   ├── test_patterns.c         # 测试图案实现
│   ├── test_patterns.h         # 测试图案接口
│   └── font.h                  # 8x16 ASCII字体库
├── docs/
│   └── superpowers/
│       └── specs/
│           └── 2025-01-24-esp32-rlcd-st7305-driver-design.md
└── README.md                   # 本文件
```

## 技术细节

### SPI配置

- **SPI控制器**：VSPI (SPI2_HOST)
- **时钟频率**：6 MHz（初始化阶段需 ≤2MHz 更稳妥，可在 `SPI_CLOCK_MHZ` 调整）
- **模式**：Mode 0 (CPOL=0, CPHA=0)
- **数据顺序**：MSB first
- **CS控制**：每页写入后释放 CS（**不要**跨页保持 CS，会导致面板同步错乱、写入失效）
- **整屏刷新**：125 页共 4125 字节作为**单次 SPI 传输**发出

### ST7305初始化参数（2.13" 122×250）

| 命令 | 参数 | 说明 |
|------|------|------|
| 0xD6 | 0x17, 0x02 | NVM Load Control |
| 0xD1 | 0x01 | Booster 使能 |
| 0xC0 | 0x0E, 0x05 | 栅压 VGH=15V, VGL=-7.5V |
| 0xC1 | 0x3C,0x3E,0x3C,0x3C | VSHP ≈4.8V |
| 0xC2 | 0x23,0x21,0x23,0x23 | VSLP ≈1V |
| 0xC4 | 0x5A,0x5C,0x5A,0x5A | VSHN ≈-3.6V |
| 0xC5 | 0x37,0x35,0x37,0x37 | VSLN ≈0.2V |
| 0xD8 | 0xA6, 0xE9 | OSC 设置（开启振荡器） |
| **0xB2** | **0x05** | **帧率 HPM=16/25.5Hz**（关键：过高会导致黑色不实、出现横纹） |
| 0xB3 | E5 F6 17 77 77 77 77 77 77 71 | HPM Gate EQ（**必须 10 个参数**） |
| 0xB4 | 05 46 77 77 77 77 76 45 | LPM Gate EQ（8 个参数） |
| 0x62 | 0x32,0x03,0x1F | Gate Timing |
| 0xB7 | 0x13 | Source EQ 使能 |
| 0xB0 | 0x3F | 栅极行数 = 252 行 |
| 0x11 | — | Sleep Out（延时 120ms） |
| 0xC9 | 0x00 | 源电压选择 |
| 0x36 | 0x48 | MADCTL（MX=1, DO=1） |
| 0x3A | 0x11 | 数据格式（单色 1bpp） |
| 0xB9 | 0x20 | Gamma：Mono |
| 0xB8 | 0x29 | 面板设置（单行间隔 + 两行交错） |
| 0x2A | 0x19, 0x23 | 列地址（11 个单元） |
| 0x2B | 0x00, 0x7C | 行地址（125 页） |
| 0x35 | 0x00 | TE 设置 |
| 0xD0 | 0xFF | Auto Power Down |
| 0x38 | — | 高功耗模式（HPM） |
| 0x29 | — | Display ON |
| 0x20 | — | 关闭反显 |
| 0xBB | 0x4F | 允许清空显存 |

> 注意：CASET(0x2A)/RASET(0x2B) 各只接受 **2 个参数**，多发会导致整条序列错位。

### 显存组织

ST7305 采用 4 列 × 2 行 打包的显存格式：
- **逻辑分辨率**：122 × 250 像素
- **显存布局**：33 字节/行 × 125 行 = **4125 字节**
- **每字节**：打包 4 列 × 2 行（bit7/5/3/1 = 上一行，bit6/4/2/0 = 下一行）
- **坐标映射**：`real_x = x + 10`（左偏 10 列），`byte = real_y*33 + real_x/4`，`bit = 7 - ((real_x%4)*2 + y%2)`
- **显存缓冲区**：4KB 左右（125×33 = 4125 字节）
- **显示颜色**：bit=1 显示白色，bit=0 显示黑色（底部计时区因此单独反色实现白底黑字）

## 性能参数

- **SPI 传输时间**：约 6 ms（4125 字节 @ 6MHz）
- **面板刷新周期**：约 39 ms（HPM 25.5Hz）
- **计时区局部刷新**：每 100 ms 一次（仅写底部 20 页）
- **内存占用**：
  - 代码：约 35KB
  - RAM：约 8KB（含 4125 字节显存缓冲区）

## 常见问题（已踩过的坑）

| 现象 | 原因 | 解决 |
|------|------|------|
| 完全无显示，但能读 ID | 漏接 VCI（Pin 16） | 用 24 引脚转接板，VCC/IOVCC/VCI 全部接 3.3V |
| 满屏雪花且不变化 | 数据未写入显存 | 检查 CS 是否跨页保持（不要保持）、CASET/RASET 参数数量 |
| 初始化后画面错乱 | 命令参数个数不对 | B3h 需 10 参、D8h 需 2 参、CASET/RASET 各 2 参 |
| 实心黑区有横向条纹 | 帧率过高，液晶未充分稳定 | `0xB2 = 0x05`（16/25.5Hz） |
| 黑色偏灰、白点多 | 低功耗模式 0x39 或高帧率 | 用 `0x38` 高功耗 + 低帧率 |
| 画面有刷新条/残影 | 低功耗模式（0x39）刷新太慢 | 改用高功耗模式 `0x38` |
| 烧录报 "No serial data received" | 串口被占用/板子卡死 | 关闭占用进程、重新插拔 USB、按 RST |

## 参考资料

- [鱼鹰光电产品页面](https://yuyinglcd.com/ch/products/1/17/260)
- ST7305数据手册（Sitronix）
- ESP-IDF SPI驱动文档

## 许可证

MIT License

## 作者

Generated with Claude Code
