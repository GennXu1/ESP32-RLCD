/**
 * @file lcd_display.c
 * @brief LCD显示功能实现
 *
 * 实现像素绘制、图形绘制、文字显示等高级功能
 */

#include "lcd_display.h"
#include "font.h"
#include <string.h>
#include <esp_log.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "LCD_DISPLAY";

// 显存缓冲区：125页 × 33字节 = 4125字节
// 每字节打包4列×2行：bit7/5/3/1=上一行4列，bit6/4/2/0=下一行4列
// 逻辑坐标左偏10列，按 x/4、y/2 折算
#define FRAME_PAGES     125
#define FRAME_BYTES_ROW 33
static uint8_t frame_buffer[FRAME_PAGES][FRAME_BYTES_ROW];

// LCD访问互斥锁（主循环与计时任务共享）
static SemaphoreHandle_t lcd_mutex = NULL;

void lcd_lock(void)
{
    if (!lcd_mutex) {
        lcd_mutex = xSemaphoreCreateMutex();
    }
    if (lcd_mutex) {
        xSemaphoreTake(lcd_mutex, portMAX_DELAY);
    }
}

void lcd_unlock(void)
{
    if (lcd_mutex) {
        xSemaphoreGive(lcd_mutex);
    }
}

/**
 * @brief 将帧缓冲区数据转换为ST7305格式并发送
 */
void lcd_update(void)
{
    // 调用者需持有 lcd_lock()
    // 地址窗口：列 0x19~0x23（11列），行 0x00~0x7C（125页）
    st7305_set_address_window(0x19, 0x00, 0x23, 0x7C);

    // 整屏4125字节一次性写入（与参考实现一致）
    st7305_write_data_bulk((const uint8_t *)frame_buffer,
                           FRAME_PAGES * FRAME_BYTES_ROW);
}

/**
 * @brief 仅刷新底部计时区域（支持多页）
 * @param y 计时区域起始Y坐标
 * @param h 计时区域高度（像素）
 */
void lcd_update_timer(uint8_t y, uint8_t h)
{
    // 调用者需持有 lcd_lock()
    uint8_t page_start = y / 2;
    uint8_t page_end = (y + h - 1) / 2;

    st7305_set_address_window(0x19, page_start, 0x23, page_end);
    // 连续多页一次性写入
    st7305_write_data_bulk((const uint8_t *)frame_buffer[page_start],
                           (size_t)(page_end - page_start + 1) * FRAME_BYTES_ROW);
}

/**
 * @brief 清屏
 */
void lcd_clear(uint8_t color)
{
    uint8_t fill_value = color ? 0xFF : 0x00;

    // 清空显存
    for (int page = 0; page < FRAME_PAGES; page++) {
        memset(frame_buffer[page], fill_value, FRAME_BYTES_ROW);
    }

    ESP_LOGD(TAG, "Screen cleared with color: %d", color);
}

/**
 * @brief 绘制单个像素
 * 每字节4列×2行：bit7/5/3/1=上一行4列，bit6/4/2/0=下一行4列
 * 逻辑坐标先左偏10列，再按 x/4、y/2 折算
 */
void lcd_draw_pixel(uint8_t x, uint8_t y, uint8_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) {
        return;  // 超出屏幕范围
    }

    uint16_t real_x = (uint16_t)(x + 10);
    uint8_t real_y = y / 2;
    uint8_t byte_index = (real_x / 4);           // 0..32
    uint8_t one_two = (y % 2 == 0) ? 0 : 1;      // 0=上一行, 1=下一行
    uint8_t line_bit = (real_x % 4) * 2;         // 0,2,4,6
    uint8_t write_bit = (uint8_t)(7 - (line_bit + one_two));

    if (byte_index >= FRAME_BYTES_ROW) {
        return;
    }

    if (color) {
        frame_buffer[real_y][byte_index] |= (uint8_t)(1U << write_bit);
    } else {
        frame_buffer[real_y][byte_index] &= (uint8_t)~(1U << write_bit);
    }
}

/**
 * @brief 绘制线段（Bresenham算法）
 */
void lcd_draw_line(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        lcd_draw_pixel(x0, y0, color);

        if ((x0 == x1) && (y0 == y1)) break;

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/**
 * @brief 绘制矩形边框
 */
void lcd_draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color)
{
    // 绘制四条边
    lcd_draw_line(x, y, x + w - 1, y, color);         // 上边
    lcd_draw_line(x, y + h - 1, x + w - 1, y + h - 1, color);  // 下边
    lcd_draw_line(x, y, x, y + h - 1, color);         // 左边
    lcd_draw_line(x + w - 1, y, x + w - 1, y + h - 1, color);  // 右边
}

/**
 * @brief 绘制小字数字串（5x7字体，可缩放）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param str 字符串（ASCII）
 * @param color 颜色
 * @param scale 缩放倍数（每个字形像素占的屏幕像素）
 */
void lcd_draw_small_string(uint8_t x, uint8_t y, const char *str, uint8_t color)
{
    while (*str) {
        char c = *str;
        uint8_t idx = (c >= 32 && c <= 126) ? (uint8_t)(c - 32) : 0;

        for (int row = 0; row < 7; row++) {
            uint8_t bits = font_5x7[idx][row];
            for (int col = 0; col < 5; col++) {
                if (bits & (0x10 >> col)) {
                    lcd_draw_pixel(x + col, y + row, color);
                }
            }
        }
        x += 6;  // 字符宽5像素 + 1像素字间距
        str++;
    }
}

/**
 * @brief 绘制小字数字串（5x7字体，可缩放）
 * @param x 左上角X坐标
 * @param y 左上角Y坐标
 * @param str 字符串（ASCII）
 * @param color 颜色
 * @param scale 缩放倍数
 */
void lcd_draw_small_string_scaled(uint8_t x, uint8_t y, const char *str,
                                   uint8_t color, uint8_t scale)
{
    if (scale == 0) scale = 1;

    while (*str) {
        char c = *str;
        uint8_t idx = (c >= 32 && c <= 126) ? (uint8_t)(c - 32) : 0;

        for (int row = 0; row < 7; row++) {
            uint8_t bits = font_5x7[idx][row];
            for (int col = 0; col < 5; col++) {
                if (bits & (0x10 >> col)) {
                    uint8_t px = x + col * scale;
                    uint8_t py = y + row * scale;
                    for (int sy = 0; sy < scale; sy++) {
                        for (int sx = 0; sx < scale; sx++) {
                            if ((px + sx) < LCD_WIDTH && (py + sy) < LCD_HEIGHT) {
                                lcd_draw_pixel(px + sx, py + sy, color);
                            }
                        }
                    }
                }
            }
        }
        x += 6 * scale;  // 5像素宽 + 1像素间距，都按scale放大
        str++;
    }
}

/**
 * @brief 绘制填充矩形
 */
void lcd_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color)
{
    for (uint8_t i = 0; i < h; i++) {
        for (uint8_t j = 0; j < w; j++) {
            lcd_draw_pixel(x + j, y + i, color);
        }
    }
}

/**
 * @brief 绘制单个字符（8x16字体）
 */
void lcd_draw_char(uint8_t x, uint8_t y, char c, uint8_t color)
{
    if (c < 32 || c > 126) {
        c = '?';  // 不可打印字符显示为问号
    }

    uint8_t char_index = c - 32;

    // 8x16字体：每个字符16字节，每字节8像素
    for (int row = 0; row < 16; row++) {
        uint8_t line_data = font_8x16[char_index][row];
        for (int col = 0; col < 8; col++) {
            if (line_data & (0x80 >> col)) {
                lcd_draw_pixel(x + col, y + row, color);
            }
        }
    }
}

/**
 * @brief 绘制字符串（8x16字体）
 */
void lcd_draw_string(uint8_t x, uint8_t y, const char *str, uint8_t color)
{
    uint8_t cursor_x = x;

    while (*str) {
        // 检查是否超出屏幕右边界
        if (cursor_x + 8 > LCD_WIDTH) {
            break;
        }

        lcd_draw_char(cursor_x, y, *str, color);
        cursor_x += 8;  // 字符宽度8像素
        str++;
    }
}
