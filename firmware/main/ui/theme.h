#pragma once

#include "lvgl.h"

/**
 * @file
 * @brief Màu của theme Paper.
 */

#define THEME_COLOR_BG          lv_color_hex(0xF3F0E8)   /**< Nền màn hình */
#define THEME_COLOR_SURFACE     lv_color_hex(0xFFFFFF)   /**< Nền thẻ, nút và dock */
#define THEME_COLOR_OUTLINE     lv_color_hex(0xE6DFD1)   /**< Viền và vạch ngăn trên nền trắng */
#define THEME_COLOR_DIVIDER     lv_color_hex(0xEFE9DD)   /**< Vạch ngăn giữa các dòng trong danh sách */
#define THEME_COLOR_PRESSED     lv_color_hex(0xF3EEE5)   /**< Nền nút trên dock khi đang nhấn */
#define THEME_COLOR_TEXT        lv_color_hex(0x1B1A17)   /**< Chữ chính */
#define THEME_COLOR_TEXT_DIM    lv_color_hex(0x5E594F)   /**< Chữ phụ */
#define THEME_COLOR_TEXT_FAINT  lv_color_hex(0x8A8377)   /**< Chữ ít quan trọng */
#define THEME_COLOR_ACCENT      lv_color_hex(0xC2410C)   /**< Màu nhấn */
#define THEME_COLOR_ACCENT_DARK lv_color_hex(0x9A3409)   /**< Cạnh dưới và nền khi nhấn của nút màu nhấn */
#define THEME_COLOR_ACCENT_SOFT lv_color_hex(0xFBE3D3)   /**< Nền nhạt của mục đang chọn */
#define THEME_COLOR_GOOD        lv_color_hex(0x237032)   /**< Trạng thái tốt: pin, đã kết nối */
#define THEME_COLOR_GOOD_SOFT   lv_color_hex(0xDCEEDF)   /**< Nền nhạt của trạng thái tốt */
#define THEME_COLOR_BAD         lv_color_hex(0xC92A2A)   /**< Trạng thái lỗi: mất kết nối với PC */
#define THEME_COLOR_BAD_SOFT    lv_color_hex(0xF9DCDC)   /**< Nền nhạt của trạng thái lỗi */
#define THEME_COLOR_CPU         lv_color_hex(0x0F766E)   /**< Số liệu CPU */
#define THEME_COLOR_GPU         lv_color_hex(0x4D7C0F)   /**< Số liệu GPU */
#define THEME_COLOR_MEMORY      lv_color_hex(0x6D4FC2)   /**< Số liệu bộ nhớ */
#define THEME_COLOR_NETWORK     lv_color_hex(0xC2410C)   /**< Số liệu mạng */
#define THEME_COLOR_UPLOAD      lv_color_hex(0x2463A6)   /**< Tốc độ tải lên */
#define THEME_COLOR_TRACK       lv_color_hex(0xE4DED1)   /**< Nền thanh tiến độ */
#define THEME_COLOR_HANDLE      lv_color_hex(0xD9D0BF)   /**< Vạch gợi ý vuốt */
#define THEME_COLOR_KEY_EDGE    lv_color_hex(0xDDD3C1)   /**< Cạnh dưới của nút nổi */
#define THEME_COLOR_KEY_PRESSED lv_color_hex(0xF7F3EC)   /**< Nền nút nổi khi nhấn */
#define THEME_COLOR_KEY_SHADOW  lv_color_hex(0x503C1E)   /**< Bóng đổ của nút nổi */
