# ESP32 RLCD ST7305 驱动程序设计文档

## 概述

为ESP32-WROOM-32开发板编写驱动程序，驱动鱼鹰光电2.13寸反射式LCD屏幕（YDP213H001-V3），并包含屏幕功能测试程序。

## 屏幕规格

- **型号**：YDP213H001-V3
- **制造商**：深圳市鹰光电科技（Osprey Optoelectronics）
- **尺寸**：2.13英寸
- **分辨率**：122×250像素（宽×高）
- **显示模式**：单色反射式TFT LCD
- **驱动IC**：ST7305（Sitronix）
- **接口**：4线SPI
- **工作电压**：2.55V - 3.3V

## 硬件连接

### GPIO分配

| ESP32 GPIO | LCD引脚 | 功能说明 |
|------------|---------|----------|
| GPIO 18    | LCD_SCLK | SPI时钟信号 |
| GPIO 23    | LCD_SDI  | SPI数据输入（MOSI） |
| GPIO 5     | LCD_CS   | 片选信号（低电平有效） |
| GPIO 2     | LCD_D/C  | 数据/命令选择（高=数据，低=命令） |
| GPIO 4     | LCD_RES  | 复位信号（低电平有效） |
| 3.3V       | VCC/IOVCC| 电源 |
| GND        | GND      | 地线 |

### SPI配置

- **SPI控制器**：VSPI（SPI2_HOST）
- **SPI模式**：Mode 0 (CPOL=0, CPHA=0)
- **最大时钟频率**：10 MHz（保守值，ST7305支持更高频率）
- **数据位顺序**：MSB first
- **CS引脚**：硬件控制
- **DC引脚**：软件控制（GPIO 2）

## ST7305初始化序列

从ST7305数据手册第50-52页提取的完整初始化序列：

```c
// 1. 硬件复位
LCD_RES = 0;  // 拉低复位
Delay_ms(10);
LCD_RES = 1;  // 释放复位
Delay_ms(120);

// 2. 软件复位
Write_Command(0x01);  // SWRESET
Delay_ms(120);

// 3. NVM Load Control
Write_Command(0xD6);  // NVMLOADCTRL
Write_Data(0x17);     // VGH=15V
Write_Data(0x02);     // VGL=-10V

// 4. Booster Enable
Write_Command(0xD1);  // BSTEN
Write_Data(0x01);     // 启用booster

// 5. Gate Voltage Control
Write_Command(0xC0);  // GCTRL
Write_Data(0x0E);     // VSHP设置
Write_Data(0x0A);     // VSHN设置

// 6. Source Voltage Settings
Write_Command(0xC1);  // VSHPCTRL
Write_Data(0x41);     // VSHP1
Write_Data(0x41);     // VSHP2
Write_Data(0x41);     // VSHP3
Write_Data(0x41);     // VSHP4

Write_Command(0xC2);  // VSLPCTRL
Write_Data(0x32);     // VSLP1
Write_Data(0x32);     // VSLP2
Write_Data(0x32);     // VSLP3
Write_Data(0x32);     // VSLP4

Write_Command(0xC4);  // VSHNCTRL
Write_Data(0x46);     // VSHN1
Write_Data(0x46);     // VSHN2
Write_Data(0x46);     // VSHN3
Write_Data(0x46);     // VSHN4

Write_Command(0xC5);  // VSLNCTRL
Write_Data(0x46);     // VSLN1
Write_Data(0x46);     // VSLN2
Write_Data(0x46);     // VSLN3
Write_Data(0x46);     // VSLN4

// 7. Frame Rate Control
Write_Command(0xB2);  // FRCTRL
Write_Data(0x12);     // HPM=32Hz, LPM=1Hz

// 8. Gate EQ Control (HPM)
Write_Command(0xB3);  // GTUPEQH
Write_Data(0xE5);
Write_Data(0xF6);
Write_Data(0x05);
Write_Data(0x46);

// 9. Gate EQ Control (LPM)
Write_Command(0xB4);  // GTUPEQL
Write_Data(0x05);
Write_Data(0x46);
Write_Data(0x77);
Write_Data(0x77);
Write_Data(0x77);
Write_Data(0x77);
Write_Data(0x76);
Write_Data(0x45);

// 10. Source EQ Enable
Write_Command(0xB7);  // SOUEQ
Write_Data(0x13);

// 11. Gate Line Setting
Write_Command(0xB0);  // GATESET
Write_Data(0x50);     // 320 lines

// 12. Sleep Out
Write_Command(0x11);  // SLPOUT
Delay_ms(120);

// 13. OSC Setting
Write_Command(0xD8);  // OSCSET
Write_Data(0x80);     // 51Hz

// 14. Source Voltage Select
Write_Command(0xC9);  // VSHLSEL
Write_Data(0x00);     // 选择VSHP1/VSLP1/VSHN1/VSLN1

// 15. Memory Data Access Control
Write_Command(0x36);  // MADCTL
Write_Data(0x48);     // 扫描方向设置

// 16. Data Format Select
Write_Command(0x3A);  // DTFORM
Write_Data(0x10);     // 单色模式

// 17. Gamma Mode Setting
Write_Command(0xB9);  // GAMAMS
Write_Data(0x20);     // 单色Gamma

// 18. Panel Setting
Write_Command(0xB8);  // PNLSET
Write_Data(0x00);     // 2线交错面板布局

// 19. Column Address Setting
Write_Command(0x2A);  // CASET
Write_Data(0x13);     // 起始列 (19)
Write_Data(0x28);     // 结束列 (40)

// 20. Row Address Setting
Write_Command(0x2B);  // RASET
Write_Data(0x00);     // 起始行 (0)
Write_Data(0x9F);     // 结束行 (159)

// 21. Tearing Effect Line On
Write_Command(0x35);  // TEON
Write_Data(0x00);

// 22. Enable Auto Power Down
Write_Command(0xD0);  // AUTOPWRCTRL
Write_Data(0xFF);

// 23. Low Power Mode ON
Write_Command(0x39);  // LPM

// 24. Display ON
Write_Command(0x29);  // DISPON
```

## 软件架构

### 项目结构

```
esp32-rlcd/
├── CMakeLists.txt              # CMake构建配置
├── sdkconfig                   # ESP-IDF配置
├── main/
│   ├── CMakeLists.txt          # 主程序构建配置
│   ├── main.c                  # 主程序入口
│   ├── st7305_driver.c         # ST7305驱动实现
│   ├── st7305_driver.h         # ST7305驱动接口
│   ├── lcd_display.c           # 显示功能（绘制图形、文字）
│   ├── lcd_display.h           # 显示功能接口
│   ├── font.h                  # 字库数据
│   └── test_patterns.c         # 测试图案
├── components/                 # 自定义组件（如有）
└── docs/
    └── superpowers/
        └── specs/
            └── 2025-01-24-esp32-rlcd-st7305-driver-design.md
```

### 核心模块

#### 1. ST7305驱动模块（st7305_driver.c/h）

**职责**：
- 硬件初始化（SPI总线、GPIO配置）
- 底层通信（命令/数据发送）
- 屏幕初始化序列
- 基本控制（开/关显示、睡眠/唤醒、复位）

**关键函数**：
```c
esp_err_t st7305_init(void);
void st7305_write_command(uint8_t cmd);
void st7305_write_data(uint8_t data);
void st7305_write_data_bulk(const uint8_t *data, size_t len);
void st7305_set_address_window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void st7305_reset(void);
void st7305_sleep_in(void);
void st7305_sleep_out(void);
void st7305_display_on(void);
void st7305_display_off(void);
```

#### 2. 显示功能模块（lcd_display.c/h）

**职责**：
- 像素绘制
- 几何图形绘制（点、线、矩形、圆）
- 文字显示
- 屏幕清屏
- 显存管理

**关键函数**：
```c
void lcd_clear(uint8_t color);
void lcd_draw_pixel(uint8_t x, uint8_t y, uint8_t color);
void lcd_draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color);
void lcd_draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);
void lcd_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);
void lcd_draw_char(uint8_t x, uint8_t y, char c, uint8_t color);
void lcd_draw_string(uint8_t x, uint8_t y, const char *str, uint8_t color);
void lcd_update(void);  // 刷新显存到屏幕
```

#### 3. 测试图案模块（test_patterns.c）

**职责**：
- 生成各种测试图案
- 演示屏幕功能

**测试图案**：
1. **棋盘格测试**：8×8像素方块交替显示
2. **灰阶渐变测试**：从左到右灰度递变
3. **色阶条纹测试**：垂直条纹（黑/白交替）
4. **边框测试**：屏幕边框加粗显示
5. **网格测试**：网格线检测像素对齐

## 显存管理

ST7305采用特殊的显存组织方式：
- **实际显示分辨率**：122×250像素
- **显存分辨率**：40×160字节（3bit/像素，但只用1bit）
- **显存映射**：每行40字节，每字节8像素，但只使用低3位

**像素格式**：
- 1 = 白色（反射）
- 0 = 黑色（吸收）

**显存写入流程**：
1. 设置地址窗口（CASET/RASET）
2. 发送RAMWR命令 (0x2C)
3. 连续写入显存数据

## 测试程序流程

```c
void app_main() {
    // 1. 初始化
    esp_log_level_set("*", ESP_LOG_INFO);
    st7305_init();
    lcd_clear(WHITE);
    lcd_update();
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 2. 测试循环
    while(1) {
        // 测试1：棋盘格
        lcd_clear(WHITE);
        draw_checkerboard();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试2：灰阶渐变
        lcd_clear(WHITE);
        draw_gradient();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试3：垂直条纹
        lcd_clear(WHITE);
        draw_vstripes();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试4：水平条纹
        lcd_clear(WHITE);
        draw_hstripes();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试5：边框
        lcd_clear(WHITE);
        draw_border();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试6：网格
        lcd_clear(WHITE);
        draw_grid();
        lcd_update();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
```

## 技术约束

1. **SPI速度**：初始使用10MHz，如稳定可提升至20MHz
2. **刷新率**：反射式LCD刷新较慢（约200-500ms），测试间隔设置为2秒
3. **内存占用**：显存缓冲区约6.4KB（40×160字节）
4. **电源要求**：3.3V稳定供电，峰值电流约10mA

## 参考资料

- [鱼鹰光电YDP213H001-V3规格书](https://yuyinglcd.com/ch/products/1/17/260)
- ST7305数据手册（Sitronix）
- ESP-IDF SPI Master驱动文档

## 验收标准

- ✅ 屏幕成功初始化
- ✅ 能够清屏（全白/全黑）
- ✅ 能够显示各种测试图案（棋盘格、渐变、条纹、网格）
- ✅ 图案显示正确，无坏点或错位
- ✅ 刷新稳定，无闪烁或撕裂
- ✅ 代码结构清晰，模块化设计
- ✅ 提供完整的接线说明和注释
