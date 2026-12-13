/**
 * @file st7305_driver.c
 * @brief ST7305 LCD驱动IC实现
 *
 * 实现ST7305驱动IC的SPI通信和初始化序列
 * 适用于鱼鹰光电YDP213H001-V3 2.13寸反射式LCD屏幕
 */

#include "st7305_driver.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ST7305";

// SPI设备句柄
static spi_device_handle_t spi_handle = NULL;

// ST7305命令定义
#define CMD_SWRESET     0x01    // 软件复位
#define CMD_SLPOUT      0x11    // 退出睡眠
#define CMD_DISPON      0x29    // 开启显示
#define CMD_DISPOFF     0x28    // 关闭显示
#define CMD_CASET       0x2A    // 列地址设置
#define CMD_RASET       0x2B    // 行地址设置
#define CMD_RAMWR       0x2C    // 显存写入
#define CMD_MADCTL      0x36    // 显存访问控制
#define CMD_DTFORM      0x3A    // 数据格式选择
#define CMD_SLPIN       0x10    // 进入睡眠

/**
 * @brief SPI传输前回调（设置DC引脚）
 */
static void lcd_spi_pre_transfer_callback(spi_transaction_t *t)
{
    int dc = (int)t->user;
    gpio_set_level(PIN_NUM_DC, dc);
}

/**
 * @brief 毫秒级延时
 */
static void delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

esp_err_t st7305_init(void)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Initializing ST7305 LCD driver...");

    // 1. 配置GPIO
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << PIN_NUM_DC) | (1ULL << PIN_NUM_RST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure GPIO: %s", esp_err_to_name(ret));
        return ret;
    }

    // 2. 配置SPI总线
    // SDI引脚是双向的，用于读取ST7305 ID时作为MISO
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MOSI,  // SDI双向，读ID时作MISO
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * LCD_HEIGHT * 2 + 8,
        .flags = SPICOMMON_BUSFLAG_MASTER
    };

    ret = spi_bus_initialize(LCD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return ret;
    }

    // 3. 配置SPI设备
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = SPI_CLOCK_MHZ * 1000 * 1000,
        .mode = 0,                          // SPI Mode 0
        .spics_io_num = PIN_NUM_CS,
        .queue_size = 7,
        .pre_cb = lcd_spi_pre_transfer_callback
        // 移除HALFDUPLEX，允许读取ID
    };

    ret = spi_bus_add_device(LCD_SPI_HOST, &devcfg, &spi_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SPI device: %s", esp_err_to_name(ret));
        spi_bus_free(LCD_SPI_HOST);
        return ret;
    }

    // 4. 硬件复位
    st7305_reset();

    // 5. ST7305初始化序列
    ESP_LOGI(TAG, "Sending initialization sequence...");

    // ===== 2.13" 122x250 完整初始化序列（开源驱动/U8g2） =====

    // NVM Load Control
    st7305_write_command(0xD6);
    st7305_write_data(0x17);
    st7305_write_data(0x02);

    // Booster Enable
    st7305_write_command(0xD1);
    st7305_write_data(0x01);

    // VGH=15V, VGL=-7.5V
    st7305_write_command(0xC0);
    st7305_write_data(0x0E);
    st7305_write_data(0x05);

    // VSHP 4.8V (原值)
    st7305_write_command(0xC1);
    st7305_write_data(0x3C);
    st7305_write_data(0x3E);
    st7305_write_data(0x3C);
    st7305_write_data(0x3C);

    // VSLP ~1V
    st7305_write_command(0xC2);
    st7305_write_data(0x23);
    st7305_write_data(0x21);
    st7305_write_data(0x23);
    st7305_write_data(0x23);

    // VSHN -3.6V (原值)
    st7305_write_command(0xC4);
    st7305_write_data(0x5A);
    st7305_write_data(0x5C);
    st7305_write_data(0x5A);
    st7305_write_data(0x5A);

    // VSLN 0.22V
    st7305_write_command(0xC5);
    st7305_write_data(0x37);
    st7305_write_data(0x35);
    st7305_write_data(0x37);
    st7305_write_data(0x37);

    // OSC Setting (开启OSC)
    st7305_write_command(0xD8);
    st7305_write_data(0xA6);
    st7305_write_data(0xE9);

    // 帧率 HPM=32Hz LPM=8Hz
    st7305_write_command(0xB2);
    st7305_write_data(0x05);

    // HPM Gate EQ
    st7305_write_command(0xB3);
    st7305_write_data(0xE5);
    st7305_write_data(0xF6);
    st7305_write_data(0x17);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x71);

    // LPM Gate EQ
    st7305_write_command(0xB4);
    st7305_write_data(0x05);
    st7305_write_data(0x46);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x77);
    st7305_write_data(0x76);
    st7305_write_data(0x45);

    // Gate Timing
    st7305_write_command(0x62);
    st7305_write_data(0x32);
    st7305_write_data(0x03);
    st7305_write_data(0x1F);

    // Source EQ Enable
    st7305_write_command(0xB7);
    st7305_write_data(0x13);

    // Gate Line = 252 行
    st7305_write_command(0xB0);
    st7305_write_data(0x3F);

    // Sleep Out
    st7305_write_command(0x11);
    delay_ms(10);

    // Source Voltage Select
    st7305_write_command(0xC9);
    st7305_write_data(0x00);

    // Memory Data Access
    st7305_write_command(0x36);
    st7305_write_data(0x48);

    // Data Format Select
    st7305_write_command(0x3A);
    st7305_write_data(0x11);

    // Gamma: Mono
    st7305_write_command(0xB9);
    st7305_write_data(0x20);

    // Panel Setting: DPSCN=01(单行间隔) + LAY=00(两行交错)
    st7305_write_command(0xB8);
    st7305_write_data(0x29);

    // 列地址 0x19~0x23
    st7305_write_command(0x2A);
    st7305_write_data(0x19);
    st7305_write_data(0x23);

    // 行地址 0x00~0x7C
    st7305_write_command(0x2B);
    st7305_write_data(0x00);
    st7305_write_data(0x7C);

    // De-stress off
    st7305_write_command(0x72);
    st7305_write_data(0x13);

    // TE Setting
    st7305_write_command(0x35);
    st7305_write_data(0x00);

    // Auto Power Down
    st7305_write_command(0xD0);
    st7305_write_data(0xFF);

    // High Power Mode ON
    st7305_write_command(0x38);

    // Display ON
    st7305_write_command(0x29);

    // 允许清空显存
    st7305_write_command(0xBB);
    st7305_write_data(0x4F);

    delay_ms(50);

    ESP_LOGI(TAG, "ST7305 initialization complete!");
    return ESP_OK;
}

void st7305_write_command(uint8_t cmd)
{
    esp_err_t ret;
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &cmd,
        .user = (void *)0    // DC=0表示命令
    };
    ret = spi_device_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send command 0x%02X: %s", cmd, esp_err_to_name(ret));
    }
}

void st7305_write_data(uint8_t data)
{
    esp_err_t ret;
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &data,
        .user = (void *)1    // DC=1表示数据
    };
    ret = spi_device_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send data 0x%02X: %s", data, esp_err_to_name(ret));
    }
}

void st7305_write_data_bulk(const uint8_t *data, size_t len)
{
    esp_err_t ret;
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
        .user = (void *)1    // DC=1表示数据
    };
    ret = spi_device_transmit(spi_handle, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send bulk data: %s", esp_err_to_name(ret));
    }
}


esp_err_t st7305_read_data_bulk(uint8_t *data, size_t len)
{
    spi_transaction_t t = {
        .length = len * 8,
        .rx_buffer = data,
        .user = (void *)1    // DC=1
    };
    return spi_device_transmit(spi_handle, &t);
}

uint32_t st7305_read_id(void)
{
    uint8_t cmd = 0x04;  // RDDID
    uint8_t id[4] = {0, 0, 0, 0};
    esp_err_t ret;

    // 发送RDDID命令（DC=0）
    spi_transaction_t t_cmd = {
        .length = 8,
        .tx_buffer = &cmd,
        .user = (void *)0
    };
    ret = spi_device_transmit(spi_handle, &t_cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RDDID command failed: %s", esp_err_to_name(ret));
        return 0xFFFFFF;
    }

    // 读取3字节ID（DC=1）
    spi_transaction_t t_read = {
        .length = 24,        // 3字节 = 24位
        .rx_buffer = id,
        .user = (void *)1
    };
    ret = spi_device_transmit(spi_handle, &t_read);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RDDID read failed: %s", esp_err_to_name(ret));
        return 0xFFFFFF;
    }

    ESP_LOGI(TAG, "ST7305 ID: %02X %02X %02X", id[0], id[1], id[2]);
    return ((uint32_t)id[0] << 16) | ((uint32_t)id[1] << 8) | id[2];
}

esp_err_t st7305_read_status(uint8_t status[3])
{
    uint8_t cmd = 0x09;  // RDDST
    esp_err_t ret;

    // 发送RDDST命令（DC=0）
    spi_transaction_t t_cmd = {
        .length = 8,
        .tx_buffer = &cmd,
        .user = (void *)0
    };
    ret = spi_device_transmit(spi_handle, &t_cmd);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RDDST command failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 等待ST7305准备数据
    vTaskDelay(pdMS_TO_TICKS(5));

    // 读取3字节状态（DC=1），此事务结束后释放CS
    spi_transaction_t t_read = {
        .length = 24,
        .rx_buffer = status,
        .user = (void *)1
    };
    ret = spi_device_transmit(spi_handle, &t_read);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "RDDST read failed: %s", esp_err_to_name(ret));
        return ret;
    }

    return ESP_OK;
}

void st7305_set_address_window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{
    // CASET: 只有2个参数（XS, XE），不是4个！
    st7305_write_command(CMD_CASET);
    st7305_write_data(x0);   // XS (起始列)
    st7305_write_data(x1);   // XE (结束列)

    // RASET: 只有2个参数（YS, YE），不是4个！
    st7305_write_command(CMD_RASET);
    st7305_write_data(y0);   // YS (起始行)
    st7305_write_data(y1);   // YE (结束行)

    // 准备写入显存
    st7305_write_command(CMD_RAMWR);
}

void st7305_reset(void)
{
    gpio_set_level(PIN_NUM_RST, 0);
    delay_ms(10);
    gpio_set_level(PIN_NUM_RST, 1);
    delay_ms(120);
    ESP_LOGI(TAG, "Hardware reset complete");
}

void st7305_sleep_in(void)
{
    st7305_write_command(CMD_SLPIN);
    delay_ms(10);
}

void st7305_sleep_out(void)
{
    st7305_write_command(CMD_SLPOUT);
    delay_ms(120);
}

void st7305_display_on(void)
{
    st7305_write_command(CMD_DISPON);
}

void st7305_display_off(void)
{
    st7305_write_command(CMD_DISPOFF);
}
