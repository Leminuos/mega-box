#include "ui/monitor_memory.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/monitor_parts.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define CARD_X          8     /**< Mép trái của thẻ, pixel */
#define CARD_Y          44    /**< Mép trên của thẻ, pixel */
#define CARD_WIDTH      304   /**< Chiều ngang thẻ, pixel */
#define CARD_HEIGHT     158   /**< Chiều cao thẻ, pixel */
#define CARD_RADIUS     14    /**< Bán kính góc thẻ, pixel */
#define CARD_PADDING_X  12    /**< Khoảng cách từ mép trái và phải của thẻ tới nội dung, pixel */
#define CARD_PADDING_Y  9     /**< Khoảng cách từ mép trên của thẻ tới nội dung, pixel */
#define ROW_WIDTH       (CARD_WIDTH - 2 * CARD_PADDING_X)
#define ROW_GAP         6     /**< Khoảng cách giữa hai dòng, pixel */
#define METER_HEIGHT    28    /**< Chiều cao dòng RAM và VRAM, pixel */
#define DISK_HEIGHT     17    /**< Chiều cao dòng ổ đĩa, pixel */
#define DISK_NAME_WIDTH 24    /**< Chỗ dành cho tên ổ, dài hơn thì cắt bớt, pixel */
#define DISK_NAME_GAP   4     /**< Khoảng cách từ tên ổ tới thanh mức, pixel */
#define DISK_NOTE_WIDTH 92    /**< Chỗ dành cho phần trăm và dung lượng, pixel */
#define DISK_BAR_WIDTH  (ROW_WIDTH - DISK_NAME_WIDTH - DISK_NOTE_WIDTH)
#define BAR_HEIGHT      6     /**< Chiều cao thanh mức, pixel */
#define DISK_BAR_OFFSET 2     /**< Thanh mức thấp hơn giữa dòng để ngang với giữa chữ, pixel */
#define BAR_RADIUS      3     /**< Bán kính góc thanh mức, pixel */
#define MB_PER_GB       1024
#define GB_PER_TB       1024
#define MIN_TB_IN_GB    1000  /**< Từ mức này thì hiện dung lượng bằng TB */
#define SECONDS_PER_MINUTE  60
#define MINUTES_PER_HOUR    60
#define HOURS_PER_DAY       24

/**
 * @brief Một dòng có thanh mức
 */
typedef struct {
    lv_obj_t *row;    /**< Khung chứa cả dòng */
    lv_obj_t *name;   /**< Tên bên trái */
    lv_obj_t *note;   /**< Dung lượng bên phải */
    lv_obj_t *bar;    /**< Phần đã đầy của thanh mức */
} meter_t;

static lv_obj_t *s_uptime;
static meter_t s_ram;
static meter_t s_vram;
static lv_obj_t *s_divider;
static meter_t s_disks[PC_DISKS_MAX];

static lv_obj_t *create_row(lv_obj_t *card, int32_t height)
{
    lv_obj_t *row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, ROW_WIDTH, height);
    return row;
}

static meter_t create_memory(lv_obj_t *card, const char *name, lv_color_t color)
{
    meter_t meter;
    meter.row = create_row(card, METER_HEIGHT);
    meter.name = text_create(meter.row, name, THEME_COLOR_TEXT);
    meter.note = text_create(meter.row, "", THEME_COLOR_TEXT);
    lv_obj_align(meter.note, LV_ALIGN_TOP_RIGHT, 0, 0);

    lv_obj_t *track = box_create(meter.row, ROW_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    meter.bar = box_create(track, 0, BAR_HEIGHT, BAR_RADIUS, color);
    return meter;
}

static meter_t create_disk(lv_obj_t *card)
{
    meter_t meter;
    meter.row = create_row(card, DISK_HEIGHT);
    meter.name = text_create(meter.row, "", THEME_COLOR_TEXT);
    lv_label_set_long_mode(meter.name, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_width(meter.name, DISK_NAME_WIDTH - DISK_NAME_GAP);
    lv_obj_align(meter.name, LV_ALIGN_LEFT_MID, 0, 0);
    meter.note = text_create(meter.row, "", THEME_COLOR_TEXT_DIM);
    lv_obj_align(meter.note, LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t *track = box_create(meter.row, DISK_BAR_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_LEFT_MID, DISK_NAME_WIDTH, DISK_BAR_OFFSET);
    meter.bar = box_create(track, 0, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TEXT_FAINT);
    return meter;
}

static void show_uptime(int32_t seconds)
{
    if (seconds == PC_STATS_UNKNOWN) {
        lv_label_set_text(s_uptime, "--");
        return;
    }

    const int minutes = seconds / SECONDS_PER_MINUTE;
    const int hours = minutes / MINUTES_PER_HOUR;
    const int days = hours / HOURS_PER_DAY;
    if (days > 0) {
        lv_label_set_text_fmt(s_uptime, "đã bật %d ngày %d giờ", days, hours % HOURS_PER_DAY);
    } else if (hours > 0) {
        lv_label_set_text_fmt(s_uptime, "đã bật %d giờ %d phút", hours, minutes % MINUTES_PER_HOUR);
    } else {
        lv_label_set_text_fmt(s_uptime, "đã bật %d phút", minutes);
    }
}

static void show_memory(const meter_t *meter, int32_t used_mb, uint32_t total_mb)
{
    char text[MONITOR_TEXT_SIZE];
    monitor_format_memory(used_mb, total_mb, text);
    lv_label_set_text(meter->note, text);

    const bool is_known = used_mb != PC_STATS_UNKNOWN && total_mb > 0;
    const int64_t width = is_known ? (int64_t)ROW_WIDTH * used_mb / total_mb : 0;
    lv_obj_set_width(meter->bar, LV_MIN(width, ROW_WIDTH));
}

static void show_disk(const meter_t *meter, const pc_disk_t *disk)
{
    const int percent = ((uint64_t)disk->used_mb * 100 + disk->total_mb / 2) / disk->total_mb;
    const int gb = ((uint64_t)disk->total_mb + MB_PER_GB / 2) / MB_PER_GB;
    const int tenths = (gb * 10 + GB_PER_TB / 2) / GB_PER_TB;

    lv_label_set_text(meter->name, disk->name);
    lv_obj_set_width(meter->bar, (uint64_t)DISK_BAR_WIDTH * disk->used_mb / disk->total_mb);
    if (gb < MIN_TB_IN_GB) {
        lv_label_set_text_fmt(meter->note, "%d%% · %d GB", percent, gb);
    } else if (tenths % 10 == 0) {
        lv_label_set_text_fmt(meter->note, "%d%% · %d TB", percent, tenths / 10);
    } else {
        lv_label_set_text_fmt(meter->note, "%d%% · %d,%d TB", percent, tenths / 10, tenths % 10);
    }
}

static void show_disks(void)
{
    pc_disk_t disks[PC_DISKS_MAX];
    const size_t count = pc_stats_get_disks(disks);

    lv_obj_set_flag(s_divider, LV_OBJ_FLAG_HIDDEN, count == 0);
    for (size_t i = 0; i < PC_DISKS_MAX; i++) {
        lv_obj_set_flag(s_disks[i].row, LV_OBJ_FLAG_HIDDEN, i >= count);
        if (i < count) {
            show_disk(&s_disks[i], &disks[i]);
        }
    }
}

void monitor_memory_create(lv_obj_t *page)
{
    s_uptime = monitor_header_create(page, "BỘ NHỚ", THEME_COLOR_MEMORY);

    lv_obj_t *card = box_create(page, CARD_WIDTH, CARD_HEIGHT, CARD_RADIUS, THEME_COLOR_SURFACE);
    lv_obj_set_pos(card, CARD_X, CARD_Y);
    lv_obj_set_style_outline_width(card, 1, 0);
    lv_obj_set_style_outline_color(card, THEME_COLOR_OUTLINE, 0);
    lv_obj_set_style_pad_hor(card, CARD_PADDING_X, 0);
    lv_obj_set_style_pad_top(card, CARD_PADDING_Y, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, ROW_GAP, 0);

    s_ram = create_memory(card, "RAM", THEME_COLOR_MEMORY);
    s_vram = create_memory(card, "VRAM", THEME_COLOR_GPU);
    s_divider = box_create(card, ROW_WIDTH, 1, 0, THEME_COLOR_DIVIDER);
    for (size_t i = 0; i < PC_DISKS_MAX; i++) {
        s_disks[i] = create_disk(card);
    }
}

void monitor_memory_refresh(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);
    pc_stats_t stats;
    pc_stats_get(&stats);

    // Chu kỳ khác 0 là đã nhận thông tin, lúc đó VRAM bằng 0 nghĩa là PC không có card rời
    const bool has_no_vram = info.interval_s != 0 && info.vram_total_mb == 0;
    lv_obj_set_flag(s_vram.row, LV_OBJ_FLAG_HIDDEN, has_no_vram);

    show_uptime(stats.uptime_s);
    show_memory(&s_ram, stats.ram_used_mb, info.ram_total_mb);
    show_memory(&s_vram, stats.vram_used_mb, info.vram_total_mb);
    show_disks();
}
