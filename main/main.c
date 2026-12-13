/**
 * @file main.c
 * @brief ESP32 RLCD ST7305主程序
 *
 * 鱼鹰光电2.13寸反射式LCD屏幕测试程序
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "st7305_driver.h"
#include "lcd_display.h"
#include "test_patterns.h"

static const char *TAG = "MAIN";

// 底部时间区域（两行，2倍缩放字体）
#define TIMER_REGION_Y   210   // 计时区起始y
#define TIMER_REGION_H   40    // 计时区高度（覆盖底部40像素）
#define TIMER_LINE1_Y    214   // 第一行 hh:mm:ss 起始y
#define TIMER_LINE2_Y    230   // 第二行 .xxx ms 起始y
#define TIMER_TEXT_X     13    // 文本居中（8字符×6×2=96px，居中(122-96)/2=13）
#define TIMER_SCALE      2     // 2倍缩放
#define TIMER_REFRESH_MS 100   // 100ms刷新一次（10Hz，减少闪烁）

/**
 * @brief 仅绘制计时区到显存（白底黑字，不刷新）
 */
static void lcd_draw_timer_only(void)
{
    char buf1[16];
    char buf2[16];
    uint32_t ms = (uint32_t)esp_timer_get_time() / 1000ULL;
    uint32_t total_s = ms / 1000;
    uint32_t h = total_s / 3600;
    uint32_t m = (total_s % 3600) / 60;
    uint32_t s = total_s % 60;
    uint32_t msec = ms % 1000;

    snprintf(buf1, sizeof(buf1), "%02lu:%02lu:%02lu",
             (unsigned long)h, (unsigned long)m, (unsigned long)s);
    snprintf(buf2, sizeof(buf2), ".%03lu ms",
             (unsigned long)msec);

    // 计时区颜色反转：bit=0显示白色背景，bit=1显示黑色文字
    // 背景：COLOR_BLACK(0) → 面板显示白色
    lcd_fill_rect(0, TIMER_REGION_Y, LCD_WIDTH, TIMER_REGION_H, COLOR_BLACK);

    // 文字：COLOR_WHITE(1) → 面板显示黑色
    // 第一行：hh:mm:ss（2倍字体）
    lcd_draw_small_string_scaled(TIMER_TEXT_X, TIMER_LINE1_Y, buf1,
                                 COLOR_WHITE, TIMER_SCALE);
    // 第二行：.xxx ms（2倍字体）
    lcd_draw_small_string_scaled(TIMER_TEXT_X, TIMER_LINE2_Y, buf2,
                                 COLOR_WHITE, TIMER_SCALE);
}

/**
 * @brief 绘制计时区并刷新（持锁调用）
 * 单次刷新：白底黑字一次完成
 */
static void lcd_draw_timer(void)
{
    lcd_draw_timer_only();
    lcd_update_timer(TIMER_REGION_Y, TIMER_REGION_H);
}

/**
 * @brief 绘制图案并刷新（持锁，保证原子性）
 * 先画图案，再叠加计时区白底黑字，避免图案覆盖计时区造成闪烁
 */
static void draw_pattern(void (*fn)(void))
{
    lcd_lock();
    fn();
    lcd_draw_timer_only();
    lcd_update();
    lcd_unlock();
}

/**
 * @brief 计时任务（独立刷新，不跟背景同步）
 */
static void timer_task(void *arg)
{
    (void)arg;
    while (1) {
        lcd_lock();
        lcd_draw_timer();
        lcd_unlock();
        vTaskDelay(pdMS_TO_TICKS(TIMER_REFRESH_MS));
    }
}

/**
 * @brief 应用程序主入口
 */
void app_main(void)
{
    ESP_LOGI(TAG, "=== ESP32 RLCD ST7305 Test Program ===");
    ESP_LOGI(TAG, "Screen: YDP213H001-V3 (2.13 inch, 122x250)");
    ESP_LOGI(TAG, "Driver IC: ST7305");

    // 1. 初始化ST7305驱动
    ESP_LOGI(TAG, "Initializing ST7305 LCD...");
    esp_err_t ret = st7305_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize LCD! Error: %s", esp_err_to_name(ret));
        return;
    }
    ESP_LOGI(TAG, "LCD initialized successfully!");

    // 2. 清屏（白色背景）
    ESP_LOGI(TAG, "Clearing screen...");
    lcd_lock();
    lcd_clear(COLOR_WHITE);
    lcd_update();
    lcd_unlock();
    vTaskDelay(pdMS_TO_TICKS(200));

    // 2.5 启动独立计时任务（20Hz刷新）
    xTaskCreatePinnedToCore(timer_task, "timer_task", 4096, NULL, 5, NULL, 1);
    vTaskDelay(pdMS_TO_TICKS(100));

    // 3. 测试循环
    int test_count = 0;
    while (1) {
        test_count++;
        ESP_LOGI(TAG, "=== Test Round %d ===", test_count);

        // 测试1：全白屏
        ESP_LOGI(TAG, "Test 1: Full White");
        draw_pattern(test_full_white);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试2：全黑屏
        ESP_LOGI(TAG, "Test 2: Full Black");
        draw_pattern(test_full_black);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试3：棋盘格
        ESP_LOGI(TAG, "Test 3: Checkerboard Pattern");
        draw_pattern(test_checkerboard);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试4：灰阶渐变
        ESP_LOGI(TAG, "Test 4: Gradient Pattern");
        draw_pattern(test_gradient);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试5：垂直条纹
        ESP_LOGI(TAG, "Test 5: Vertical Stripes");
        draw_pattern(test_vertical_stripes);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试6：水平条纹
        ESP_LOGI(TAG, "Test 6: Horizontal Stripes");
        draw_pattern(test_horizontal_stripes);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试7：边框
        ESP_LOGI(TAG, "Test 7: Border");
        draw_pattern(test_border);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试8：网格
        ESP_LOGI(TAG, "Test 8: Grid");
        draw_pattern(test_grid);
        vTaskDelay(pdMS_TO_TICKS(2000));

        // 测试9：文字显示
        ESP_LOGI(TAG, "Test 9: Text Display");
        draw_pattern(test_text);
        vTaskDelay(pdMS_TO_TICKS(3000));

        ESP_LOGI(TAG, "=== Test Round %d Complete ===", test_count);
    }
}
