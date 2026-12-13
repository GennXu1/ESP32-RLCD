/**
 * @file st7305_driver.h
 * @brief ST7305 LCD驱动IC接口定义
 *
 * 适用于鱼鹰光电YDP213H001-V3 2.13寸反射式LCD屏幕
 */

#ifndef ST7305_DRIVER_H
#define ST7305_DRIVER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// 屏幕参数
#define LCD_WIDTH   122     // 屏幕宽度（像素）
#define LCD_HEIGHT  250     // 屏幕高度（像素）

// 颜色定义（单色屏幕）
// 图案使用：bit=1 显示白色，bit=0 显示黑色
#define COLOR_WHITE 1
#define COLOR_BLACK 0

// GPIO引脚定义
#define PIN_NUM_MOSI    23      // SPI数据输出（连接到LCD_SDI）
#define PIN_NUM_CLK     18      // SPI时钟（连接到LCD_SCLK）
#define PIN_NUM_CS      5       // 片选信号（连接到LCD_CS）
#define PIN_NUM_DC      2       // 数据/命令选择（连接到LCD_D/C）
#define PIN_NUM_RST     4       // 复位信号（连接到LCD_RES）
#define PIN_NUM_BUSY    -1      // 忙信号（可选，未使用）

// SPI配置
// 注意：不能使用SPI_HOST作为宏名，ESP-IDF的hal/spi_types.h已定义SPI_HOST=SPI1_HOST
#define LCD_SPI_HOST    SPI2_HOST   // 使用VSPI (SPI2)
#define SPI_CLOCK_MHZ   6           // SPI时钟频率（MHz，读模式需≥150ns周期）

/**
 * @brief 初始化ST7305驱动
 * @return esp_err_t 初始化结果
 */
esp_err_t st7305_init(void);

/**
 * @brief 读取ST7305显示ID（RDDID 0x04）
 * @return 24位ID，失败返回0xFFFFFF
 */
uint32_t st7305_read_id(void);

/**
 * @brief 批量读取数据（需先发送读命令）
 */
esp_err_t st7305_read_data_bulk(uint8_t *data, size_t len);

/**
 * @brief 读取ST7305显示状态（RDDST 0x09）
 * @param status 输出3字节状态
 * @return esp_err_t
 */
esp_err_t st7305_read_status(uint8_t status[3]);

/**
 * @brief 发送命令到ST7305
 * @param cmd 命令字节
 */
void st7305_write_command(uint8_t cmd);

/**
 * @brief 发送单个数据字节到ST7305
 * @param data 数据字节
 */
void st7305_write_data(uint8_t data);

/**
 * @brief 批量发送数据到ST7305
 * @param data 数据缓冲区指针
 * @param len 数据长度
 */
void st7305_write_data_bulk(const uint8_t *data, size_t len);


/**
 * @brief 设置显存地址窗口
 * @param x0 起始X坐标
 * @param y0 起始Y坐标
 * @param x1 结束X坐标
 * @param y1 结束Y坐标
 */
void st7305_set_address_window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);

/**
 * @brief 硬件复位
 */
void st7305_reset(void);

/**
 * @brief 进入睡眠模式
 */
void st7305_sleep_in(void);

/**
 * @brief 退出睡眠模式
 */
void st7305_sleep_out(void);

/**
 * @brief 开启显示
 */
void st7305_display_on(void);

/**
 * @brief 关闭显示
 */
void st7305_display_off(void);

#ifdef __cplusplus
}
#endif

#endif // ST7305_DRIVER_H
