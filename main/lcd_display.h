/**
 * @file lcd_display.h
 * @brief LCD显示功能接口
 *
 * 提供像素绘制、图形绘制、文字显示等高级功能
 */

#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

#include <stdint.h>
#include "st7305_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 清屏
 * @param color 颜色（COLOR_WHITE 或 COLOR_BLACK）
 */
void lcd_clear(uint8_t color);

/**
 * @brief 绘制单个像素
 * @param x X坐标 (0-121)
 * @param y Y坐标 (0-249)
 * @param color 颜色
 */
void lcd_draw_pixel(uint8_t x, uint8_t y, uint8_t color);

/**
 * @brief 绘制线段
 * @param x0 起始X坐标
 * @param y0 起始Y坐标
 * @param x1 结束X坐标
 * @param y1 结束Y坐标
 * @param color 颜色
 */
void lcd_draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color);

/**
 * @brief 绘制矩形边框
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 宽度
 * @param h 高度
 * @param color 颜色
 */
void lcd_draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);

/**
 * @brief 绘制填充矩形
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param w 宽度
 * @param h 高度
 * @param color 颜色
 */
void lcd_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);

/**
 * @brief 绘制单个字符（8x16字体）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param c 要显示的字符
 * @param color 颜色
 */
void lcd_draw_char(uint8_t x, uint8_t y, char c, uint8_t color);

/**
 * @brief 绘制字符串（8x16字体）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param str 字符串指针
 * @param color 颜色
 */
void lcd_draw_string(uint8_t x, uint8_t y, const char *str, uint8_t color);

/**
 * @brief 绘制小字数字串（5x7字体，1:1像素）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param str 字符串指针
 * @param color 颜色
 */
void lcd_draw_small_string(uint8_t x, uint8_t y, const char *str, uint8_t color);

/**
 * @brief 绘制小字数字串（5x7字体，可缩放）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param str 字符串指针
 * @param color 颜色
 * @param scale 缩放倍数
 */
void lcd_draw_small_string_scaled(uint8_t x, uint8_t y, const char *str,
                                  uint8_t color, uint8_t scale);

/**
 * @brief 仅刷新底部计时区域（支持多页）
 * @param y 计时区域起始Y坐标
 * @param h 计时区域高度（像素）
 */
void lcd_update_timer(uint8_t y, uint8_t h);

/**
 * @brief 获取LCD互斥锁（修改显存+刷新时需成对调用）
 */
void lcd_lock(void);

/**
 * @brief 释放LCD互斥锁
 */
void lcd_unlock(void);

/**
 * @brief 刷新显存到屏幕
 */
void lcd_update(void);

#ifdef __cplusplus
}
#endif

#endif // LCD_DISPLAY_H
