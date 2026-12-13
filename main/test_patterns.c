/**
 * @file test_patterns.c
 * @brief LCD测试图案生成
 *
 * 生成各种测试图案用于验证屏幕显示功能
 */

#include "test_patterns.h"
#include "lcd_display.h"
#include "st7305_driver.h"

/**
 * @brief 绘制棋盘格图案（8×8像素方块）
 */
void test_checkerboard(void)
{
    lcd_clear(COLOR_WHITE);

    for (int y = 0; y < LCD_HEIGHT; y += 8) {
        for (int x = 0; x < LCD_WIDTH; x += 8) {
            // 交替绘制黑色方块
            if (((x / 8) + (y / 8)) % 2 == 0) {
                lcd_fill_rect(x, y, 8, 8, COLOR_BLACK);
            }
        }
    }
}

/**
 * @brief 绘制灰阶渐变图案（从左到右）
 */
void test_gradient(void)
{
    lcd_clear(COLOR_WHITE);

    // 由于是单色屏幕，使用不同的线条密度模拟灰度
    for (int x = 0; x < LCD_WIDTH; x++) {
        int density = (x * 16) / LCD_WIDTH;  // 0-15的密度值

        for (int y = 0; y < LCD_HEIGHT; y++) {
            // 根据密度决定是否绘制像素
            if ((y % 16) < density) {
                lcd_draw_pixel(x, y, COLOR_BLACK);
            }
        }
    }
}

/**
 * @brief 绘制垂直条纹（黑/白交替）
 */
void test_vertical_stripes(void)
{
    lcd_clear(COLOR_WHITE);

    for (int x = 0; x < LCD_WIDTH; x += 4) {
        if ((x / 4) % 2 == 0) {
            lcd_fill_rect(x, 0, 4, LCD_HEIGHT, COLOR_BLACK);
        }
    }
}

/**
 * @brief 绘制水平条纹（黑/白交替）
 */
void test_horizontal_stripes(void)
{
    lcd_clear(COLOR_WHITE);

    for (int y = 0; y < LCD_HEIGHT; y += 4) {
        if ((y / 4) % 2 == 0) {
            lcd_fill_rect(0, y, LCD_WIDTH, 4, COLOR_BLACK);
        }
    }
}

/**
 * @brief 绘制屏幕边框（10像素宽）
 */
void test_border(void)
{
    lcd_clear(COLOR_WHITE);

    // 绘制10像素宽的边框
    lcd_fill_rect(0, 0, LCD_WIDTH, 10, COLOR_BLACK);              // 上边
    lcd_fill_rect(0, LCD_HEIGHT - 10, LCD_WIDTH, 10, COLOR_BLACK); // 下边
    lcd_fill_rect(0, 0, 10, LCD_HEIGHT, COLOR_BLACK);              // 左边
    lcd_fill_rect(LCD_WIDTH - 10, 0, 10, LCD_HEIGHT, COLOR_BLACK); // 右边
}

/**
 * @brief 绘制网格图案（10像素间隔）
 */
void test_grid(void)
{
    lcd_clear(COLOR_WHITE);

    // 绘制垂直线
    for (int x = 0; x < LCD_WIDTH; x += 10) {
        for (int y = 0; y < LCD_HEIGHT; y++) {
            lcd_draw_pixel(x, y, COLOR_BLACK);
        }
    }

    // 绘制水平线
    for (int y = 0; y < LCD_HEIGHT; y += 10) {
        for (int x = 0; x < LCD_WIDTH; x++) {
            lcd_draw_pixel(x, y, COLOR_BLACK);
        }
    }
}

/**
 * @brief 绘制测试文字
 */
void test_text(void)
{
    lcd_clear(COLOR_WHITE);

    lcd_draw_string(0, 0, "ESP32-RLCD", COLOR_BLACK);
    lcd_draw_string(0, 20, "ST7305 Driver", COLOR_BLACK);
    lcd_draw_string(0, 40, "2.13 inch Test", COLOR_BLACK);
    lcd_draw_string(0, 60, "122x250 Pixels", COLOR_BLACK);
    lcd_draw_string(0, 80, "Osprey Opto", COLOR_BLACK);
}

/**
 * @brief 全黑屏测试
 */
void test_full_black(void)
{
    lcd_clear(COLOR_BLACK);
}

/**
 * @brief 全白屏测试
 */
void test_full_white(void)
{
    lcd_clear(COLOR_WHITE);
}
