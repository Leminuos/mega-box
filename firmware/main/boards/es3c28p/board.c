#include "boards/board.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board_pins.h"

#define LCD_PIXEL_CLOCK_HZ      (40 * 1000 * 1000)   /**< Tần số SPI */
#define LCD_MAX_TRANSFER_BYTES  (BOARD_LCD_V_RES * 40 * sizeof(uint16_t))   /**< Một lần DMA gửi 40 dòng ngang */
#define LCD_TRANS_QUEUE_DEPTH   10
#define LCD_RESET_WAIT_MS       120   /**< ILI9341 cần 120 ms từ lúc reset đến lệnh thoát chế độ ngủ */

#define I2C_CLOCK_HZ            (400 * 1000)   /**< Tần số I2C */

static const char *TAG = "board";

static board_display_t s_display = {
    .width = BOARD_LCD_V_RES,
    .height = BOARD_LCD_H_RES,
    .swap_xy = true,
    .mirror_x = true,
    .mirror_y = false,
};

static i2c_master_bus_handle_t s_i2c_bus;
static esp_lcd_touch_handle_t s_touch;

// Thông số nguồn và gamma của hãng cho đúng tấm màn này, bộ mặc định của driver để lại bóng mờ.
// Nguồn: https://www.lcdwiki.com/res/ES3C28P/ILI9341V_Init.txt
static const ili9341_lcd_init_cmd_t s_init_cmds[] = {
    {0xCF, (uint8_t[]){0x00, 0xC1, 0x30}, 3, 0},
    {0xED, (uint8_t[]){0x64, 0x03, 0x12, 0x81}, 4, 0},
    {0xE8, (uint8_t[]){0x85, 0x00, 0x78}, 3, 0},
    {0xCB, (uint8_t[]){0x39, 0x2C, 0x00, 0x34, 0x02}, 5, 0},
    {0xF7, (uint8_t[]){0x20}, 1, 0},
    {0xEA, (uint8_t[]){0x00, 0x00}, 2, 0},
    {0xC0, (uint8_t[]){0x13}, 1, 0},
    {0xC1, (uint8_t[]){0x13}, 1, 0},
    {0xC5, (uint8_t[]){0x22, 0x35}, 2, 0},
    {0xC7, (uint8_t[]){0xBD}, 1, 0},
    {0xB6, (uint8_t[]){0x0A, 0xA2}, 2, 0},
    {0xF6, (uint8_t[]){0x01, 0x30}, 2, 0},
    {0xB1, (uint8_t[]){0x00, 0x1B}, 2, 0},
    {0xF2, (uint8_t[]){0x00}, 1, 0},
    {0x26, (uint8_t[]){0x01}, 1, 0},
    {0xE0, (uint8_t[]){0x0F, 0x35, 0x31, 0x0B, 0x0E, 0x06, 0x49, 0xA7,
                       0x33, 0x07, 0x0F, 0x03, 0x0C, 0x0A, 0x00}, 15, 0},
    {0xE1, (uint8_t[]){0x00, 0x0A, 0x0F, 0x04, 0x11, 0x08, 0x36, 0x58,
                       0x4D, 0x07, 0x10, 0x0C, 0x32, 0x34, 0x0F}, 15, 0},
};

static esp_err_t init_backlight_pin(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << BOARD_LCD_PIN_BL,
        .mode = GPIO_MODE_OUTPUT,
    };

    ESP_RETURN_ON_ERROR(board_display_set_backlight(false), TAG, "Cannot turn backlight off");
    return gpio_config(&config);
}

static esp_err_t init_panel_io(esp_lcd_panel_io_handle_t *out_io)
{
    const spi_bus_config_t bus_config = {
        .sclk_io_num = BOARD_LCD_PIN_SCLK,
        .mosi_io_num = BOARD_LCD_PIN_MOSI,
        .miso_io_num = BOARD_LCD_PIN_MISO,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = LCD_MAX_TRANSFER_BYTES,
    };
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = BOARD_LCD_PIN_CS,
        .dc_gpio_num = BOARD_LCD_PIN_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .trans_queue_depth = LCD_TRANS_QUEUE_DEPTH,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };

    ESP_RETURN_ON_ERROR(spi_bus_initialize(BOARD_LCD_SPI_HOST, &bus_config, SPI_DMA_CH_AUTO), TAG, "SPI bus init failed");
    return esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)BOARD_LCD_SPI_HOST, &io_config, out_io);
}

static esp_err_t init_panel(esp_lcd_panel_io_handle_t io, esp_lcd_panel_handle_t *out_panel)
{
    ili9341_vendor_config_t vendor_config = {
        .init_cmds = s_init_cmds,
        .init_cmds_size = sizeof(s_init_cmds) / sizeof(s_init_cmds[0]),
    };
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = BOARD_LCD_PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
        .vendor_config = &vendor_config,
    };
    esp_lcd_panel_handle_t panel;

    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ili9341(io, &panel_config, &panel), TAG, "Cannot create panel");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "Panel reset failed");
    vTaskDelay(pdMS_TO_TICKS(LCD_RESET_WAIT_MS));
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "Panel init failed");

    // Tấm IPS này hiện màu ngược nếu không bật đảo màu
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), TAG, "Cannot invert colors");

    ESP_RETURN_ON_ERROR(esp_lcd_panel_swap_xy(panel, s_display.swap_xy), TAG, "Cannot swap axes");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(panel, s_display.mirror_x, s_display.mirror_y), TAG, "Cannot mirror");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(panel, true), TAG, "Cannot turn display on");

    *out_panel = panel;
    return ESP_OK;
}

static esp_err_t init_display(void)
{
    ESP_RETURN_ON_ERROR(init_backlight_pin(), TAG, "Backlight init failed");
    ESP_RETURN_ON_ERROR(init_panel_io(&s_display.io), TAG, "Panel IO init failed");
    ESP_RETURN_ON_ERROR(init_panel(s_display.io, &s_display.panel), TAG, "Panel setup failed");

    ESP_LOGI(TAG, "Display ready: ILI9341 %ux%u, SPI %d MHz", s_display.width, s_display.height, LCD_PIXEL_CLOCK_HZ / 1000000);
    return ESP_OK;
}

static esp_err_t init_i2c(void)
{
    const i2c_master_bus_config_t config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = BOARD_I2C_PIN_SDA,
        .scl_io_num = BOARD_I2C_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    return i2c_new_master_bus(&config, &s_i2c_bus);
}

static esp_err_t init_touch(void)
{
    esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG();
    io_config.dev_addr = BOARD_TOUCH_I2C_ADDR;
    io_config.scl_speed_hz = I2C_CLOCK_HZ;

    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(s_i2c_bus, &io_config, &io), TAG, "Touch IO init failed");

    const esp_lcd_touch_config_t config = {
        .x_max = BOARD_LCD_H_RES,
        .y_max = BOARD_LCD_V_RES,
        .rst_gpio_num = BOARD_TOUCH_PIN_RST,
        .int_gpio_num = GPIO_NUM_NC,   // Đọc định kỳ: driver chỉ báo ngắt lúc chạm, không báo lúc nhấc tay
        .levels.reset = 0,
        .flags = {
            .swap_xy = s_display.swap_xy,
            .mirror_x = s_display.mirror_x,
            .mirror_y = s_display.mirror_y,
        },
    };
    ESP_RETURN_ON_ERROR(esp_lcd_touch_new_i2c_ft5x06(io, &config, &s_touch), TAG, "FT6336G not responding");

    ESP_LOGI(TAG, "Touch ready: FT6336G");
    return ESP_OK;
}

esp_err_t board_init(void)
{
    ESP_RETURN_ON_ERROR(init_display(), TAG, "Display init failed");
    ESP_RETURN_ON_ERROR(init_i2c(), TAG, "I2C init failed");
    ESP_RETURN_ON_ERROR(init_touch(), TAG, "Touch init failed");
    return ESP_OK;
}

const board_display_t *board_get_display(void)
{
    return &s_display;
}

esp_lcd_touch_handle_t board_get_touch(void)
{
    return s_touch;
}

esp_err_t board_display_set_backlight(bool on)
{
    return gpio_set_level(BOARD_LCD_PIN_BL, on ? BOARD_LCD_BL_ON_LEVEL : !BOARD_LCD_BL_ON_LEVEL);
}
