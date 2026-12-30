#include "ui/screens/screen_list.h"

#include <stddef.h>
#include <stdint.h>

#include "ui/fonts/fonts.h"
#include "ui/key.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define GRID_X          8    /**< Mép trái của lưới, pixel */
#define GRID_Y          24   /**< Mép trên của lưới, pixel */
#define GRID_COLUMNS    2    /**< Số ô trên một hàng */
#define TILE_WIDTH      148  /**< Chiều ngang mỗi ô, pixel */
#define TILE_HEIGHT     86   /**< Chiều cao mỗi ô, pixel */
#define TILE_GAP        8    /**< Khoảng cách giữa hai ô, pixel */
#define TILE_PADDING    12   /**< Khoảng cách từ mép trái và phải của ô tới nội dung, pixel */
#define HEADER_Y        6    /**< Mép trên của tên và ghi chú, pixel */
#define VALUE_OFFSET_Y  5    /**< Số lớn nằm thấp hơn giữa ô, pixel */
#define UNIT_GAP        4    /**< Khoảng cách từ số tới đơn vị, pixel */
#define BAR_WIDTH       (TILE_WIDTH - 2 * TILE_PADDING)
#define BAR_HEIGHT      5    /**< Chiều cao thanh mức, pixel */
#define BAR_RADIUS      3    /**< Bán kính góc thanh mức, pixel */
#define BAR_BOTTOM      10   /**< Khoảng cách từ thanh mức tới đáy ô, pixel */

/**
 * @brief Nội dung một ô
 */
typedef struct {
    const char *name;    /**< Tên thông số */
    const char *note;    /**< Số liệu phụ ở góc phải */
    const char *value;   /**< Số liệu chính */
    const char *unit;    /**< Đơn vị của số liệu chính */
    int32_t percent;     /**< Phần đã đầy của thanh mức, 0 đến 100 */
    lv_color_t color;    /**< Màu của tên và thanh mức */
} tile_t;

static void create_value(lv_obj_t *tile, const tile_t *info)
{
    lv_obj_t *row = lv_obj_create(tile);
    lv_obj_remove_style_all(row);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(row, UNIT_GAP, 0);
    lv_obj_align(row, LV_ALIGN_LEFT_MID, TILE_PADDING, VALUE_OFFSET_Y);

    lv_obj_t *value = text_create(row, info->value, THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(value, &manrope_32_extrabold, 0);

    // Hai font chừa chỗ dưới chân chữ khác nhau, dời đơn vị để chân chữ thẳng hàng với số
    lv_obj_t *unit = text_create(row, info->unit, THEME_COLOR_TEXT_DIM);
    lv_obj_set_style_translate_y(unit, manrope_12_bold.base_line - manrope_32_extrabold.base_line, 0);
}

static void create_tile(lv_obj_t *screen, size_t index, const tile_t *info)
{
    const int32_t x = GRID_X + index % GRID_COLUMNS * (TILE_WIDTH + TILE_GAP);
    const int32_t y = GRID_Y + index / GRID_COLUMNS * (TILE_HEIGHT + TILE_GAP);

    lv_obj_t *tile = key_create(screen, false, TILE_WIDTH, TILE_HEIGHT);
    lv_obj_remove_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(tile, x, y);

    lv_obj_t *name = text_create(tile, info->name, info->color);
    lv_obj_set_style_text_letter_space(name, 1, 0);
    lv_obj_set_pos(name, TILE_PADDING, HEADER_Y);
    lv_obj_align(text_create(tile, info->note, THEME_COLOR_TEXT_DIM), LV_ALIGN_TOP_RIGHT, -TILE_PADDING, HEADER_Y);

    create_value(tile, info);

    lv_obj_t *track = box_create(tile, BAR_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_BOTTOM_LEFT, TILE_PADDING, -BAR_BOTTOM);
    box_create(track, BAR_WIDTH * info->percent / 100, BAR_HEIGHT, BAR_RADIUS, info->color);
}

lv_obj_t *screen_monitor_create(void)
{
    // Dữ liệu giả tới khi app gửi số liệu thật
    const tile_t tiles[] = {
        {"CPU", "56°C", "41", "%", 41, THEME_COLOR_CPU},
        {"GPU", "61°C", "37", "%", 37, THEME_COLOR_GPU},
        {"RAM", "22 / 64 GB", "35", "%", 35, THEME_COLOR_MEMORY},
        {"NET", "↑245 KB/s", "5,7", "MB/s", 52, THEME_COLOR_NETWORK},
    };

    lv_obj_t *screen = screen_create_base();
    for (size_t i = 0; i < sizeof(tiles) / sizeof(tiles[0]); i++) {
        create_tile(screen, i, &tiles[i]);
    }
    return screen;
}
