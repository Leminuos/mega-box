#include "ui/screens/screen_list.h"

#include <inttypes.h>
#include <stdint.h>

#include "esp_app_desc.h"

#include "core/battery.h"
#include "core/sys_info.h"
#include "ui/fonts/fonts.h"
#include "ui/settings_page.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define IDENTITY_Y          66    /**< Mép trên của thẻ tên box, pixel */
#define IDENTITY_HEIGHT     56    /**< Chiều cao thẻ tên box, pixel */
#define STAT_Y              130   /**< Mép trên của hàng số liệu đầu tiên, pixel */
#define STAT_WIDTH          148   /**< Chiều ngang một ô số liệu, pixel */
#define STAT_HEIGHT         43    /**< Chiều cao một ô số liệu, pixel */
#define STAT_GAP            8     /**< Khoảng cách giữa hai ô số liệu, pixel */
#define STAT_PADDING        10    /**< Khoảng cách từ mép ô tới nội dung, pixel */
#define STAT_BAR_WIDTH      (STAT_WIDTH - 2 * STAT_PADDING)

#define REFRESH_MS          1000  /**< Chu kỳ cập nhật số liệu */
#define SECONDS_PER_DAY     (24 * 60 * 60)

static lv_obj_t *s_battery_value;
static lv_obj_t *s_battery_bar;
static lv_obj_t *s_ram_value;
static lv_obj_t *s_ram_bar;
static lv_obj_t *s_flash_value;
static lv_obj_t *s_flash_bar;
static lv_obj_t *s_uptime_value;

static void create_identity(lv_obj_t *screen)
{
    lv_obj_t *card = settings_card_create(screen, 0, IDENTITY_Y, SETTINGS_ROW_WIDTH, IDENTITY_HEIGHT);

    lv_obj_t *logo = box_create(card, 36, 36, 11, THEME_COLOR_ACCENT);
    lv_obj_align(logo, LV_ALIGN_LEFT_MID, STAT_PADDING, 0);
    lv_obj_t *frame = box_create(logo, 16, 16, 4, THEME_COLOR_ACCENT);
    lv_obj_center(frame);
    lv_obj_set_style_border_width(frame, 3, 0);
    lv_obj_set_style_border_color(frame, lv_color_white(), 0);

    lv_obj_t *name = text_create(card, "Mega Box · MB-01", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(name, &manrope_16_extrabold, 0);
    lv_obj_align_to(name, logo, LV_ALIGN_OUT_RIGHT_TOP, 10, -4);

    lv_obj_t *version = text_create(card, "", THEME_COLOR_TEXT_DIM);
    lv_label_set_text_fmt(version, "Firmware %s", esp_app_get_description()->version);
    lv_obj_align_to(version, logo, LV_ALIGN_OUT_RIGHT_BOTTOM, 10, 2);
}

static lv_obj_t *create_stat(lv_obj_t *screen, int32_t column, int32_t row, const char *name)
{
    lv_obj_t *card = settings_card_create(screen, column * (STAT_WIDTH + STAT_GAP), STAT_Y + row * (STAT_HEIGHT + STAT_GAP),
                                          STAT_WIDTH, STAT_HEIGHT);
    lv_obj_set_pos(text_create(card, name, THEME_COLOR_TEXT_DIM), STAT_PADDING, 7);

    lv_obj_t *value = text_create(card, "", THEME_COLOR_TEXT);
    lv_obj_align(value, LV_ALIGN_TOP_RIGHT, -STAT_PADDING, 7);
    return value;
}

static lv_obj_t *create_stat_bar(lv_obj_t *value, lv_color_t color)
{
    lv_obj_t *track = box_create(lv_obj_get_parent(value), STAT_BAR_WIDTH, 4, 2, THEME_COLOR_TRACK);
    lv_obj_set_pos(track, STAT_PADDING, 30);
    return box_create(track, 0, 4, 2, color);
}

static void refresh(lv_timer_t *timer)
{
    const int battery = battery_get_percent();
    if (battery >= 0) {
        lv_label_set_text_fmt(s_battery_value, "%d%%", battery);
        lv_obj_set_width(s_battery_bar, STAT_BAR_WIDTH * battery / 100);
    }

    sys_stats_t stats;
    sys_info_get_stats(&stats);

    lv_label_set_text_fmt(s_ram_value, "%" PRIu32 " / %" PRIu32 " KB", stats.ram_used_kb, stats.ram_total_kb);
    lv_obj_set_width(s_ram_bar, STAT_BAR_WIDTH * stats.ram_used_kb / stats.ram_total_kb);

    const uint32_t flash_tenths_mb = stats.flash_used_kb * 10 / 1024;
    lv_label_set_text_fmt(s_flash_value, "%" PRIu32 ",%" PRIu32 " / %" PRIu32 " MB", flash_tenths_mb / 10,
                          flash_tenths_mb % 10, stats.flash_total_kb / 1024);
    lv_obj_set_width(s_flash_bar, STAT_BAR_WIDTH * stats.flash_used_kb / stats.flash_total_kb);

    const uint32_t uptime_s = stats.uptime_s;
    if (uptime_s < SECONDS_PER_DAY) {
        lv_label_set_text_fmt(s_uptime_value, "%02" PRIu32 ":%02" PRIu32 ":%02" PRIu32, uptime_s / 3600,
                              uptime_s / 60 % 60, uptime_s % 60);
    } else {
        lv_label_set_text_fmt(s_uptime_value, "%" PRIu32 " ngày %" PRIu32 " giờ", uptime_s / SECONDS_PER_DAY,
                              uptime_s / 3600 % 24);
    }
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_settings_device_create(void)
{
    lv_obj_t *screen = settings_page_create("Thiết bị");
    create_identity(screen);

    s_battery_value = create_stat(screen, 0, 0, "Pin");
    s_battery_bar = create_stat_bar(s_battery_value, THEME_COLOR_GOOD);
    lv_label_set_text(s_battery_value, "--%");   // Giữ nguyên khi chưa đọc được pin
    s_ram_value = create_stat(screen, 1, 0, "RAM");
    s_ram_bar = create_stat_bar(s_ram_value, THEME_COLOR_ACCENT);
    s_flash_value = create_stat(screen, 0, 1, "Flash");
    s_flash_bar = create_stat_bar(s_flash_value, THEME_COLOR_ACCENT);
    s_uptime_value = create_stat(screen, 1, 1, "Đã chạy");

    refresh(NULL);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, lv_timer_create(refresh, REFRESH_MS, NULL));
    return screen;
}
