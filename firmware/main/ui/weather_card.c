#include "ui/weather_card.h"

#include <stdint.h>

#include "ui/clock_text.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"

#define CARD_WIDTH      304   /**< Chiều ngang, pixel */
#define CARD_HEIGHT     98    /**< Chiều cao, pixel */
#define CARD_MARGIN     14    /**< Khoảng cách từ mép khối tới chữ, pixel */
#define RANGE_Y         67    /**< Mép trên của dòng thành phố, pixel */
#define CITY_LINE_WIDTH 127   /**< Chiều ngang dòng thành phố, phần còn lại là của đồng hồ, pixel */
#define TEXT_HEIGHT     19    /**< Chiều cao một dòng chữ manrope_12_bold, pixel */
#define MAX_CIRCLES     4     /**< Số hình tròn decor nhiều nhất của một trạng thái */

/**
 * @brief Màu của một hình decor
 */
typedef enum {
    COLOR_DECOR,    /**< Màu decor chính */
    COLOR_DECOR2,   /**< Màu decor phụ */
    COLOR_BG,       /**< Màu nền, để khoét hình bên dưới */
} decor_color_t;

/**
 * @brief Hình tròn decor, size bằng 0 là không có
 */
typedef struct {
    int16_t x;             /**< Mép trái so với khối, pixel */
    int16_t y;             /**< Mép trên so với khối, pixel */
    int16_t size;          /**< Đường kính, pixel */
    decor_color_t color;   /**< Màu */
} circle_t;

/**
 * @brief Cách vẽ một trạng thái thời tiết, màu dạng 0xRRGGBB
 */
typedef struct {
    const char *name;               /**< Tên trạng thái */
    const lv_image_dsc_t *icon;     /**< Biểu tượng */
    uint32_t bg;                    /**< Nền */
    uint32_t text;                  /**< Chữ chính */
    uint32_t text_dim;              /**< Chữ phụ */
    uint32_t decor;                 /**< Decor chính */
    uint32_t decor2;                /**< Decor phụ */
    circle_t circles[MAX_CIRCLES];  /**< Vẽ theo thứ tự, hình sau đè hình trước */
    const lv_image_dsc_t *image;    /**< Hình decor bổ sung, NULL là không có */
    int16_t image_x;                /**< Mép trái của hình decor bổ sung, pixel */
    int16_t image_y;                /**< Mép trên của hình decor bổ sung, pixel */
} look_t;

static const look_t s_looks[WEATHER_COUNT] = {
    [WEATHER_SUNNY] = {
        .name = "Nắng", .icon = &icon_weather_sunny,
        .bg = 0xFFD27A, .text = 0x2B1D00, .text_dim = 0x5C4300, .decor = 0xFFBE3D, .decor2 = 0xFFC95E,
        .circles = {{184, -80, 190, COLOR_DECOR2}, {214, -50, 130, COLOR_DECOR}},
    },
    [WEATHER_CLOUDY] = {
        .name = "Nhiều mây", .icon = &icon_weather_cloudy,
        .bg = 0xDCE3EA, .text = 0x1C2833, .text_dim = 0x475562, .decor = 0xC6D0DA, .decor2 = 0xCFD8E1,
        .circles = {{164, 62, 70, COLOR_DECOR2}, {194, 42, 100, COLOR_DECOR}, {270, 54, 64, COLOR_DECOR}},
    },
    [WEATHER_RAIN] = {
        .name = "Mưa", .icon = &icon_weather_rain,
        .bg = 0x34659A, .text = 0xFFFFFF, .text_dim = 0xE2EDF9, .decor = 0x26507D, .decor2 = 0x9DBDE0,
        .circles = {{142, -34, 66, COLOR_DECOR}, {186, -50, 96, COLOR_DECOR}, {252, -32, 80, COLOR_DECOR}},
        .image = &icon_raindrops, .image_x = 172, .image_y = 2,
    },
    [WEATHER_STORM] = {
        .name = "Dông", .icon = &icon_weather_storm,
        .bg = 0x474B5E, .text = 0xFFFFFF, .text_dim = 0xE1E3EB, .decor = 0x363A4C, .decor2 = 0xF5C542,
        .circles = {{142, -34, 66, COLOR_DECOR}, {186, -50, 96, COLOR_DECOR}, {252, -32, 80, COLOR_DECOR}},
        .image = &icon_bolt, .image_x = 176, .image_y = 2,
    },
    [WEATHER_NIGHT] = {
        .name = "Trời quang", .icon = &icon_weather_night,
        .bg = 0x232848, .text = 0xF4F2FF, .text_dim = 0xC3C6E6, .decor = 0xF3E5B5, .decor2 = 0x3A4070,
        .circles = {
            {146, -12, 38, COLOR_DECOR}, {157, -19, 36, COLOR_BG},   // Trăng khuyết
            {126, 8, 3, COLOR_DECOR}, {196, 6, 4, COLOR_DECOR},      // Sao
        },
    },
    [WEATHER_NONE] = {
        .name = "Chưa có thời tiết",
        .bg = 0xE7E1D4, .text = 0x1B1A17, .text_dim = 0x5E594F,
    },
};

static void create_circle(lv_obj_t *card, const circle_t *circle, const look_t *look)
{
    const uint32_t colors[] = {
        [COLOR_DECOR] = look->decor,
        [COLOR_DECOR2] = look->decor2,
        [COLOR_BG] = look->bg,
    };

    lv_obj_t *obj = lv_obj_create(card);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(obj, circle->x, circle->y);
    lv_obj_set_size(obj, circle->size, circle->size);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(colors[circle->color]), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

static lv_obj_t *create_image(lv_obj_t *card, const lv_image_dsc_t *source, uint32_t color)
{
    lv_obj_t *image = lv_image_create(card);
    lv_image_set_src(image, source);
    lv_obj_set_style_image_recolor(image, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_COVER, 0);
    return image;
}

static lv_obj_t *create_label(lv_obj_t *card, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(card);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    return label;
}

static void create_clock(lv_obj_t *card, const look_t *look)
{
    lv_obj_t *date = create_label(card, &manrope_12_bold, look->text_dim);
    clock_text_bind_date(date);
    lv_obj_set_pos(date, CARD_MARGIN, 9);

    lv_obj_t *time = create_label(card, &manrope_52_extrabold, look->text);
    clock_text_bind_time(time);
    lv_obj_set_style_text_letter_space(time, -2, 0);
    lv_obj_set_pos(time, CARD_MARGIN, 41);
}

static void create_city(lv_obj_t *card, const look_t *look, const weather_t *weather)
{
    lv_obj_t *range = create_label(card, &manrope_12_bold, look->text_dim);
    lv_label_set_text_fmt(range, " · %d°/%d°", weather->high, weather->low);
    lv_obj_align(range, LV_ALIGN_TOP_RIGHT, -CARD_MARGIN, RANGE_Y);

    lv_obj_t *city = create_label(card, &manrope_12_bold, look->text_dim);
    lv_label_set_text(city, weather->city);
    lv_obj_update_layout(card);   // Cần bề rộng của hai nhãn để biết tên có vừa không
    const int32_t range_width = lv_obj_get_width(range);
    const int32_t max_width = CITY_LINE_WIDTH - range_width;
    if (lv_obj_get_width(city) > max_width) {
        lv_label_set_long_mode(city, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_size(city, max_width, TEXT_HEIGHT);
    }
    lv_obj_align(city, LV_ALIGN_TOP_RIGHT, -CARD_MARGIN - range_width, RANGE_Y);
}

static void create_weather(lv_obj_t *card, const look_t *look, const weather_t *weather)
{
    lv_obj_t *name = create_label(card, &manrope_12_bold, look->text);
    lv_label_set_text(name, look->name);
    lv_obj_align(name, LV_ALIGN_TOP_RIGHT, -CARD_MARGIN, 48);
    if (weather->state == WEATHER_NONE) return;

    lv_obj_t *temp = create_label(card, &manrope_30_extrabold, look->text);
    lv_label_set_text_fmt(temp, "%d°", weather->temp);
    lv_obj_set_style_text_letter_space(temp, -1, 0);
    lv_obj_align(temp, LV_ALIGN_TOP_RIGHT, -CARD_MARGIN, 16);

    lv_obj_t *icon = create_image(card, look->icon, look->text);
    lv_obj_align_to(icon, temp, LV_ALIGN_OUT_LEFT_MID, -6, 0);

    create_city(card, look, weather);
}

lv_obj_t *weather_card_create(lv_obj_t *parent)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(card, CARD_WIDTH, CARD_HEIGHT);
    lv_obj_set_style_radius(card, 14, 0);
    lv_obj_set_style_clip_corner(card, true, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    return card;
}

void weather_card_set(lv_obj_t *card, const weather_t *weather)
{
    const look_t *look = &s_looks[weather->state];

    lv_obj_clean(card);
    lv_obj_set_style_bg_color(card, lv_color_hex(look->bg), 0);
    for (size_t i = 0; i < MAX_CIRCLES && look->circles[i].size > 0; i++) {
        create_circle(card, &look->circles[i], look);
    }
    if (look->image) {
        lv_obj_t *image = create_image(card, look->image, look->decor2);
        lv_obj_set_pos(image, look->image_x, look->image_y);
    }
    create_clock(card, look);
    create_weather(card, look, weather);
}
