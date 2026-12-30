#include "boards/board.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_codec_dev_defaults.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch_ft5x06.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "board_pins.h"

#define LCD_PIXEL_CLOCK_HZ      (40 * 1000 * 1000)   /**< Tần số SPI */
#define LCD_MAX_TRANSFER_BYTES  (BOARD_LCD_V_RES * 16 * sizeof(uint16_t))   /**< Một lần DMA gửi 16 dòng ngang */
#define LCD_TRANS_QUEUE_DEPTH   3   /**< Mỗi lần DMA đang chờ giữ một bản sao trong RAM nội, 10 KB */
#define LCD_RESET_WAIT_MS       120   /**< ILI9341 cần 120 ms từ lúc reset đến lệnh thoát chế độ ngủ */

#define BACKLIGHT_TIMER         LEDC_TIMER_0
#define BACKLIGHT_CHANNEL       LEDC_CHANNEL_0
#define BACKLIGHT_PWM_HZ        (20 * 1000)   /**< Tần số PWM */
#define BACKLIGHT_DUTY_MIN      50   /**< Duty ở độ sáng 0%, khoảng 5%, màn mờ nhưng vẫn đọc được */
#define BACKLIGHT_DUTY_MAX      ((1 << 10) - 1)   /**< Duty khi sáng nhất, theo độ phân giải 10 bit */

#define I2C_CLOCK_HZ            (400 * 1000)   /**< Tần số I2C */

#define TOUCH_REG_CTRL          0x86   /**< 0: luôn quét nhanh, 1: tự chuyển sang quét chậm khi không chạm */

#define CODEC_SETTLE_MS         100   /**< Chờ codec ổn định trước khi bật ampli */

#define BATTERY_ADC_ATTEN       ADC_ATTEN_DB_12
#define BATTERY_SAMPLES         32    /**< Số mẫu lấy trung bình để giảm nhiễu ADC */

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
static esp_codec_dev_handle_t s_speaker;
static adc_oneshot_unit_handle_t s_battery_adc;
static adc_channel_t s_battery_channel;
static adc_cali_handle_t s_battery_cali;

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

static esp_err_t init_backlight(void)
{
    const ledc_timer_config_t timer_config = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = BACKLIGHT_TIMER,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = BACKLIGHT_PWM_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel_config = {
        .gpio_num = BOARD_LCD_PIN_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BACKLIGHT_CHANNEL,
        .timer_sel = BACKLIGHT_TIMER,
        .duty = 0,
        .flags.output_invert = !BOARD_LCD_BL_ON_LEVEL,
    };

    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer_config), TAG, "Cannot configure backlight timer");
    return ledc_channel_config(&channel_config);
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
    ESP_RETURN_ON_ERROR(init_backlight(), TAG, "Backlight init failed");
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

    const uint8_t keep_active = 0;
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, TOUCH_REG_CTRL, &keep_active, 1), TAG, "Cannot keep touch active");

    ESP_LOGI(TAG, "Touch ready: FT6336G");
    return ESP_OK;
}

static esp_err_t set_amp(bool on)
{
    return gpio_set_level(BOARD_AMP_PIN_AMP_EN, on ? BOARD_AMP_ON_LEVEL : !BOARD_AMP_ON_LEVEL);
}

static esp_err_t init_amp_pin(void)
{
    const gpio_config_t config = {
        .pin_bit_mask = 1ULL << BOARD_AMP_PIN_AMP_EN,
        .mode = GPIO_MODE_OUTPUT,
    };

    ESP_RETURN_ON_ERROR(set_amp(false), TAG, "Cannot turn amplifier off");
    return gpio_config(&config);
}

static esp_err_t init_i2s(i2s_chan_handle_t *out_tx)
{
    i2s_chan_config_t chan_config = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_config.dma_frame_num = BOARD_SPEAKER_BLOCK_SAMPLES;
    chan_config.auto_clear = true;   // Hết dữ liệu thì im lặng, không lặp lại đoạn cũ
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_config, out_tx, NULL), TAG, "Cannot create I2S channel");

    const i2s_std_config_t std_config = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(BOARD_SPEAKER_SAMPLE_RATE_HZ),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = BOARD_I2S_PIN_MCLK,
            .bclk = BOARD_I2S_PIN_BCLK,
            .ws = BOARD_I2S_PIN_WS,
            .dout = BOARD_I2S_PIN_DOUT,
            .din = I2S_GPIO_UNUSED,
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(*out_tx, &std_config), TAG, "Cannot configure I2S");
    return i2s_channel_enable(*out_tx);
}

static esp_err_t init_speaker(void)
{
    i2s_chan_handle_t tx;
    ESP_RETURN_ON_ERROR(init_i2s(&tx), TAG, "I2S init failed");

    audio_codec_i2s_cfg_t i2s_config = {
        .port = I2S_NUM_0,
        .tx_handle = tx,
    };
    audio_codec_i2c_cfg_t i2c_config = {
        .port = I2C_NUM_0,
        .addr = BOARD_CODEC_I2C_ADDR << 1,   // Thư viện dùng địa chỉ dạng 8 bit
        .bus_handle = s_i2c_bus,
        .clock_speed_hz = I2C_CLOCK_HZ,
    };
    es8311_codec_cfg_t codec_config = {
        .ctrl_if = audio_codec_new_i2c_ctrl(&i2c_config),
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .pa_pin = GPIO_NUM_NC,   // Thư viện bật ampli quá sớm gây tiếng "bụp", nên tự bật bằng set_amp()
        .use_mclk = true,
    };
    ESP_RETURN_ON_FALSE(codec_config.ctrl_if, ESP_FAIL, TAG, "Codec I2C init failed");

    esp_codec_dev_cfg_t dev_config = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = es8311_codec_new(&codec_config),
        .data_if = audio_codec_new_i2s_data(&i2s_config),
    };
    ESP_RETURN_ON_FALSE(dev_config.codec_if, ESP_FAIL, TAG, "ES8311 not responding");

    s_speaker = esp_codec_dev_new(&dev_config);
    ESP_RETURN_ON_FALSE(s_speaker, ESP_FAIL, TAG, "Cannot create speaker");

    esp_codec_dev_sample_info_t format = {
        .bits_per_sample = 16,
        .channel = 1,
        .sample_rate = BOARD_SPEAKER_SAMPLE_RATE_HZ,
    };
    ESP_RETURN_ON_FALSE(esp_codec_dev_open(s_speaker, &format) == ESP_CODEC_DEV_OK, ESP_FAIL, TAG, "Cannot open speaker");

    vTaskDelay(pdMS_TO_TICKS(CODEC_SETTLE_MS));
    ESP_RETURN_ON_ERROR(set_amp(true), TAG, "Cannot turn amplifier on");

    ESP_LOGI(TAG, "Speaker ready: ES8311, %d Hz", BOARD_SPEAKER_SAMPLE_RATE_HZ);
    return ESP_OK;
}

static esp_err_t init_battery(void)
{
    adc_unit_t unit;
    ESP_RETURN_ON_ERROR(adc_oneshot_io_to_channel(BOARD_BAT_PIN_ADC, &unit, &s_battery_channel), TAG, "Battery pin has no ADC");

    const adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = unit,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_config, &s_battery_adc), TAG, "Cannot create ADC unit");

    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = BATTERY_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_battery_adc, s_battery_channel, &channel_config), TAG, "Cannot configure ADC channel");

    const adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = unit,
        .chan = s_battery_channel,
        .atten = BATTERY_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_RETURN_ON_ERROR(adc_cali_create_scheme_curve_fitting(&cali_config, &s_battery_cali), TAG, "Cannot calibrate ADC");

    ESP_LOGI(TAG, "Battery ADC ready");
    return ESP_OK;
}

esp_err_t board_init(void)
{
    // Tắt ampli trước để loa im trong lúc khởi động các phần khác
    ESP_RETURN_ON_ERROR(init_amp_pin(), TAG, "Amplifier init failed");
    ESP_RETURN_ON_ERROR(init_display(), TAG, "Display init failed");
    ESP_RETURN_ON_ERROR(init_i2c(), TAG, "I2C init failed");
    ESP_RETURN_ON_ERROR(init_touch(), TAG, "Touch init failed");
    ESP_RETURN_ON_ERROR(init_speaker(), TAG, "Speaker init failed");
    ESP_RETURN_ON_ERROR(init_battery(), TAG, "Battery init failed");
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

esp_codec_dev_handle_t board_get_speaker(void)
{
    return s_speaker;
}

esp_err_t board_read_battery_mv(int *out_mv)
{
    int sum_mv = 0;

    for (int i = 0; i < BATTERY_SAMPLES; i++) {
        int mv;
        ESP_RETURN_ON_ERROR(adc_oneshot_get_calibrated_result(s_battery_adc, s_battery_cali, s_battery_channel, &mv), TAG, "Battery ADC read failed");
        sum_mv += mv;
    }
    *out_mv = sum_mv / BATTERY_SAMPLES * BOARD_BAT_DIVIDER;
    return ESP_OK;
}

esp_err_t board_display_set_brightness(uint8_t percent)
{
    const uint32_t duty = BACKLIGHT_DUTY_MIN + (BACKLIGHT_DUTY_MAX - BACKLIGHT_DUTY_MIN) * percent / 100;

    ESP_RETURN_ON_ERROR(ledc_set_duty(LEDC_LOW_SPEED_MODE, BACKLIGHT_CHANNEL, duty), TAG, "Cannot set brightness");
    return ledc_update_duty(LEDC_LOW_SPEED_MODE, BACKLIGHT_CHANNEL);
}

esp_err_t board_display_off(void)
{
    return ledc_stop(LEDC_LOW_SPEED_MODE, BACKLIGHT_CHANNEL, !BOARD_LCD_BL_ON_LEVEL);
}
