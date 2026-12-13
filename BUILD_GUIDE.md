# ESP32 RLCD 构建和烧录指南

本指南将帮助你在一台新的ESP32-WROOM-32开发板上构建和运行鱼鹰光电2.13寸RLCD屏幕驱动程序。

## 前置要求

### 硬件
- ESP32-WROOM-32开发板 × 1
- 鱼鹰光电YDP213H001-V3 2.13寸RLCD屏幕 × 1
- 杜邦线若干
- USB数据线 × 1（用于烧录和调试）

### 软件
- **ESP-IDF v5.0或更高版本**：[下载链接](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/index.html)
- **串口驱动**：CP210x或CH340（取决于开发板）
- **终端工具**：支持串口通信（如PuTTY、MobaXterm或ESP-IDF自带的监视器）

---

## 第一步：安装ESP-IDF

### Windows用户

1. 从Espressif官网下载ESP-IDF安装器
2. 运行安装器，选择默认配置
3. 安装完成后，桌面上会出现"ESP-IDF 5.x CMD"快捷方式
4. 双击打开，会自动配置环境变量

### Linux用户

```bash
# 安装依赖
sudo apt-get install git wget flex bison gperf python3 python3-pip python3-setuptools cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0

# 克隆ESP-IDF
mkdir -p ~/esp
cd ~/esp
git clone -b v5.1.2 --recursive https://github.com/espressif/esp-idf.git

# 安装工具链
cd ~/esp/esp-idf
./install.sh esp32

# 设置环境变量（添加到.bashrc）
echo '. $HOME/esp/esp-idf/export.sh' >> ~/.bashrc
source ~/.bashrc
```

### macOS用户

```bash
# 安装依赖
brew install cmake ninja dfu-util

# 克隆ESP-IDF
mkdir -p ~/esp
cd ~/esp
git clone -b v5.1.2 --recursive https://github.com/espressif/esp-idf.git

# 安装工具链
cd ~/esp/esp-idf
./install.sh esp32

# 设置环境变量（添加到.zshrc）
echo '. $HOME/esp/esp-idf/export.sh' >> ~/.zshrc
source ~/.zshrc
```

---

## 第二步：连接硬件

按照以下接线表连接屏幕和ESP32：

```
ESP32 GPIO         LCD FPC Pin         线色建议
-----------        -----------         ----------
GPIO 18       →    LCD_SCLK           黄色（时钟）
GPIO 23       →    LCD_SDI            蓝色（数据）
GPIO 5        →    LCD_CS             绿色（片选）
GPIO 2        →    LCD_D/C            白色（数据/命令）
GPIO 4        →    LCD_RES            橙色（复位）
3.3V          →    VCC/IOVCC          红色（电源）
GND           →    GND                黑色（地）
```

**注意事项**：
- 确保使用3.3V供电，不要使用5V！
- 连接前断开ESP32电源
- FPC连接器需要使用专用转接板或焊接

---

## 第三步：编译项目

### 1. 打开ESP-IDF终端

- **Windows**：双击"ESP-IDF 5.x CMD"快捷方式
- **Linux/Mac**：打开新终端（环境变量已自动加载）

### 2. 导航到项目目录

```bash
cd /path/to/esp32-rlcd
```

### 3. 设置目标芯片

```bash
idf.py set-target esp32
```

这会自动下载必要的组件和配置文件。

### 4. 配置项目（可选）

如果需要修改配置，可以运行：

```bash
idf.py menuconfig
```

在菜单中可以调整：
- SPI时钟频率
- GPIO引脚分配
- 日志级别
- 其他高级选项

**对于首次使用，可以跳过此步骤，使用默认配置。**

### 5. 编译代码

```bash
idf.py build
```

编译过程需要1-2分钟，完成后会显示：

```
Project build complete.
To flash, run:
 idf.py flash
or
 idf.py -p (PORT) flash
```

---

## 第四步：烧录固件

### 1. 连接开发板

用USB线连接ESP32开发板到电脑。

### 2. 确认串口号

- **Windows**：
  - 打开设备管理器
  - 展开"端口(COM和LPT)"
  - 找到类似"Silicon Labs CP210x UART Bridge"或"USB-SERIAL CH340"
  - 记下COM口号（如COM3、COM5等）

- **Linux**：
  ```bash
  ls /dev/ttyUSB* /dev/ttyACM*
  ```
  通常是`/dev/ttyUSB0`或`/dev/ttyACM0`

- **macOS**：
  ```bash
  ls /dev/cu.*
  ```
  通常是`/dev/cu.SLAB_USBtoUART`或`/dev/cu.usbserial-XXXX`

### 3. 烧录固件

```bash
idf.py -p PORT flash
```

将`PORT`替换为你的实际串口号：
- Windows: `idf.py -p COM3 flash`
- Linux: `idf.py -p /dev/ttyUSB0 flash`
- macOS: `idf.py -p /dev/cu.SLAB_USBtoUART flash`

烧录过程：
```
Connecting....
Chip is ESP32-D0WD-V3 (revision v3.1)
Features: WiFi, BT, Dual Core, 240MHz, VRef calibration in efuse, Coding Scheme None
Crystal is 40MHz
MAC: xx:xx:xx:xx:xx:xx
Uploading stub...
Running stub...
Stub running...
Changing baud rate to 921600
Flash will be erased from bootloader...
...
Writing at 0x00010000... (100 %)
Wrote 229856 bytes in 4.9 seconds (375.4 kbit/s)...

Leaving...
Hard resetting via RTS pin...
```

---

## 第五步：查看运行日志

### 1. 启动串口监视器

```bash
idf.py -p PORT monitor
```

或使用组合命令（编译+烧录+监视）：

```bash
idf.py -p PORT flash monitor
```

### 2. 观察输出

你应该会看到类似以下的日志输出：

```
I (28) boot: ESP-IDF v5.1.2 2nd stage bootloader
I (28) boot: compile time Jun 10 2025 14:30:15
I (30) boot: chip revision: v3.1
I (34) boot.esp32: SPI Speed : 40MHz
I (39) boot.esp32: SPI Mode :DIO
I (43) boot.esp32: SPI Flash Size : 2MB
I (47) boot: Partition Table:
I (51) boot: ## Label            Usage          Type ST Offset   Length
I (58) boot: 0 nvs              WiFi data        01 02 00009000 00006000
I (66) boot: 1 phy_init         RF data          01 01 0000f000 00001000
I (73) boot: 2 factory          factory app      00 00 00010000 00100000
I (81) boot: End of partition table
I (85) esp_image: segment 0: paddr=00010020 vaddr=3ff80020 size=0x0a6c4ih ( 42692)
I (107) esp_image: segment 1: paddr=0001a6ec vaddr=40080000 size=0x00000ih (     0)
I (114) esp_image: segment 2: paddr=0001a6f4 vaddr=40080000 size=0x05908ih ( 22792)
I (138) esp_image: segment 3: paddr=00020004 vaddr=3ff40020 size=0x08a48ih ( 35400)
I (175) esp_image: segment 4: paddr=00028a54 vaddr=400805908 size=0x0b878ih ( 47224)
I (222) boot: Loaded app. Jumping to app...
I (223) cpu_start: Starting scheduler on APP CPU.
I (230) MAIN: === ESP32 RLCD ST7305 Test Program ===
I (240) MAIN: Screen: YDP213H001-V3 (2.13 inch, 122x250)
I (250) MAIN: Driver IC: ST7305
I (260) ST7305: Initializing ST7305 LCD driver...
I (280) ST7305: Hardware reset complete
I (280) ST7305: Sending initialization sequence...
I (580) ST7305: ST7305 initialization complete!
I (580) MAIN: LCD initialized successfully!
I (590) MAIN: Clearing screen...
I (1590) MAIN: === Test Round 1 ===
I (1590) MAIN: Test 1: Full White
I (3590) MAIN: Test 2: Full Black
I (5590) MAIN: Test 3: Checkerboard Pattern
I (7590) MAIN: Test 4: Gradient Pattern
I (9590) MAIN: Test 5: Vertical Stripes
I (11590) MAIN: Test 6: Horizontal Stripes
I (13590) MAIN: Test 7: Border
I (15590) MAIN: Test 8: Grid
I (17590) MAIN: Test 9: Text Display
I (20590) MAIN: === Test Round 1 Complete ===
...
```

### 3. 退出监视器

按 `Ctrl + ]` 退出串口监视器。

---

## 常见问题

### Q1: 编译时找不到ESP-IDF命令

**解决方法**：
- 确保在ESP-IDF终端中操作（Windows使用"ESP-IDF CMD"快捷方式）
- Linux/Mac用户确认已执行`source $IDF_PATH/export.sh`

### Q2: 烧录失败 - "Failed to connect to ESP32"

**可能原因**：
1. 串口号错误
2. 开发板未进入烧录模式
3. USB线是纯充电线（无数据功能）

**解决方法**：
1. 确认串口号是否正确
2. 按住开发板上的BOOT按钮，然后按RESET按钮，释放RESET后再释放BOOT
3. 更换USB数据线

### Q3: 屏幕不亮或显示异常

**排查步骤**：
1. 检查3.3V供电是否正常（用万用表测量）
2. 检查所有信号线是否连接牢固
3. 查看串口日志是否有错误信息
4. 尝试降低SPI速度（在`sdkconfig.defaults`中修改）

### Q4: 编译时提示内存不足

**解决方法**：
在`sdkconfig.defaults`中增加栈大小：
```
CONFIG_ESP_MAIN_TASK_STACK_SIZE=16384
```

---

## 调试技巧

### 1. 查看详细日志

修改`main.c`中的日志级别：
```c
esp_log_level_set("*", ESP_LOG_DEBUG);  // 显示所有调试信息
```

### 2. 测试单个功能

注释掉`main.c`中不需要的测试，只保留需要调试的部分。

### 3. 调整刷新速度

修改测试间隔：
```c
vTaskDelay(pdMS_TO_TICKS(5000));  // 改为5秒
```

---

## 下一步

成功运行测试程序后，你可以：

1. **修改测试内容**：编辑`test_patterns.c`添加自定义图案
2. **集成到项目中**：将驱动代码复制到你的应用项目
3. **扩展功能**：添加触摸控制、WiFi通信等
4. **优化性能**：调整SPI速度、优化显存管理

祝你开发顺利！🎉
