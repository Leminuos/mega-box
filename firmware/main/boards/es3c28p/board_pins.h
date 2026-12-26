#pragma once
#include "driver/gpio.h"

/**
 * @file
 * @brief Pinout board ES3C28P, theo lcdwiki.com.
 *
 * @warning Chỉ include trong thư mục boards/.
 */

// ---------- Màn hình ILI9341V ----------
#define BOARD_LCD_SPI_HOST      SPI2_HOST
#define BOARD_LCD_PIN_CS        GPIO_NUM_10
#define BOARD_LCD_PIN_DC        GPIO_NUM_46   /**< Mức cao: dữ liệu, mức thấp: lệnh */
#define BOARD_LCD_PIN_SCLK      GPIO_NUM_12
#define BOARD_LCD_PIN_MOSI      GPIO_NUM_11
#define BOARD_LCD_PIN_MISO      GPIO_NUM_13
#define BOARD_LCD_PIN_RST       GPIO_NUM_NC   /**< Nối chung với chân reset của ESP32-S3 */
#define BOARD_LCD_PIN_BL        GPIO_NUM_45
#define BOARD_LCD_BL_ON_LEVEL   1             /**< Mức cao: bật backlight */
#define BOARD_LCD_H_RES         240
#define BOARD_LCD_V_RES         320

// ---------- Bus I2C chung: cảm ứng + codec ----------
#define BOARD_I2C_PIN_SDA       GPIO_NUM_16
#define BOARD_I2C_PIN_SCL       GPIO_NUM_15

// ---------- Cảm ứng FT6336G ----------
#define BOARD_TOUCH_I2C_ADDR    0x38
#define BOARD_TOUCH_PIN_RST     GPIO_NUM_18   /**< Mức thấp: reset */
#define BOARD_TOUCH_PIN_INT     GPIO_NUM_17   /**< Mức thấp khi có chạm */

// ---------- Audio: Codec ES8311 + ampli SC8002B ----------
#define BOARD_CODEC_I2C_ADDR    0x18
#define BOARD_AMP_PIN_AMP_EN    GPIO_NUM_1
#define BOARD_I2S_PIN_MCLK      GPIO_NUM_4
#define BOARD_I2S_PIN_BCLK      GPIO_NUM_5
#define BOARD_I2S_PIN_WS        GPIO_NUM_7
#define BOARD_I2S_PIN_DOUT      GPIO_NUM_8
#define BOARD_I2S_PIN_DIN       GPIO_NUM_6
#define BOARD_AMP_ON_LEVEL      0             /**< Mức thấp: bật ampli */

// ---------- Pin ----------
#define BOARD_BAT_PIN_ADC       GPIO_NUM_9
#define BOARD_BAT_DIVIDER       2             /**< Điện áp pin = điện áp đo được x 2 */

// ---------- MicroSD ----------
#define BOARD_SD_PIN_CLK        GPIO_NUM_38
#define BOARD_SD_PIN_CMD        GPIO_NUM_40
#define BOARD_SD_PIN_D0         GPIO_NUM_39
#define BOARD_SD_PIN_D1         GPIO_NUM_41
#define BOARD_SD_PIN_D2         GPIO_NUM_48
#define BOARD_SD_PIN_D3         GPIO_NUM_47

// ---------- Khác ----------
#define BOARD_RGB_LED_PIN       GPIO_NUM_42
#define BOARD_BOOT_KEY_PIN      GPIO_NUM_0
