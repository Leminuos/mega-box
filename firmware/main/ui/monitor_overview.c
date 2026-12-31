#include "ui/monitor_overview.h"

#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/fonts/fonts.h"
#include "ui/key.h"
#include "ui/monitor_parts.h"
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
#define BAR_WIDTH       (TILE_WIDTH - 2 * TILE_PADDING)
#define BAR_HEIGHT      5    /**< Chiều cao thanh mức, pixel */
#define BAR_RADIUS      3    /**< Bán kính góc thanh mức, pixel */
#define BAR_BOTTOM      10   /**< Khoảng cách từ thanh mức tới đáy ô, pixel */
#define MB_PER_GB       1024
#define BYTES_PER_MB    (1024 * 1024)
#define MIN_NET_SCALE   BYTES_PER_MB  /**< Tốc độ làm đầy thanh NET ít nhất phải bằng mức này, byte mỗi giây */

/**
 * @brief Các phần của một ô thay đổi theo số liệu
 */
typedef struct {
    number_t number;   /**< Số lớn */
    lv_obj_t *note;    /**< Số liệu phụ ở góc phải */
    lv_obj_t *bar;     /**< Phần đã đầy của thanh mức */
} tile_t;

static tile_t s_tiles[PC_PART_COUNT];
static uint8_t s_parts;
static monitor_tile_cb_t s_on_tile_clicked;

static void on_tile_clicked(lv_event_t *e)
{
    s_on_tile_clicked((pc_part_t)(uintptr_t)lv_event_get_user_data(e));
}

static tile_t create_tile(lv_obj_t *page, int32_t index, pc_part_t part, const char *name, lv_color_t color)
{
    const int32_t x = GRID_X + index % GRID_COLUMNS * (TILE_WIDTH + TILE_GAP);
    const int32_t y = GRID_Y + index / GRID_COLUMNS * (TILE_HEIGHT + TILE_GAP);

    lv_obj_t *card = key_create(page, false, TILE_WIDTH, TILE_HEIGHT);
    lv_obj_set_pos(card, x, y);
    lv_obj_add_event_cb(card, on_tile_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)part);

    lv_obj_t *name_label = text_create(card, name, color);
    lv_obj_set_style_text_letter_space(name_label, 1, 0);
    lv_obj_set_pos(name_label, TILE_PADDING, HEADER_Y);

    lv_obj_t *note_label = text_create(card, "", THEME_COLOR_TEXT_DIM);
    lv_obj_align(note_label, LV_ALIGN_TOP_RIGHT, -TILE_PADDING, HEADER_Y);

    lv_obj_t *track = box_create(card, BAR_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_BOTTOM_LEFT, TILE_PADDING, -BAR_BOTTOM);

    const number_t number = number_create(card, &manrope_32_extrabold, &manrope_12_bold, "%");
    lv_obj_align(number.row, LV_ALIGN_LEFT_MID, TILE_PADDING, VALUE_OFFSET_Y);

    return (tile_t){
        .number = number,
        .note = note_label,
        .bar = box_create(track, 0, BAR_HEIGHT, BAR_RADIUS, color),
    };
}

static void show_percent(const tile_t *tile, int32_t percent)
{
    if (percent == PC_STATS_UNKNOWN) {
        lv_label_set_text(tile->number.value, "--");
        lv_obj_set_width(tile->bar, 0);
        return;
    }
    lv_label_set_text_fmt(tile->number.value, "%d", (int)percent);
    lv_obj_set_width(tile->bar, BAR_WIDTH * percent / 100);
}

static int32_t round_to_gb(int32_t mb)
{
    return (mb + MB_PER_GB / 2) / MB_PER_GB;
}

static void show_cpu(const tile_t *tile, const pc_stats_t *stats)
{
    show_percent(tile, stats->cpu_percent);
    monitor_show_value(tile->note, stats->cpu_temp, "°C");
}

static void show_gpu(const tile_t *tile, const pc_stats_t *stats)
{
    show_percent(tile, stats->gpu_percent);
    monitor_show_value(tile->note, stats->gpu_temp, "°C");
}

static void show_memory(const tile_t *tile, const pc_stats_t *stats)
{
    const int32_t used_mb = stats->ram_used_mb;
    const int32_t total_mb = stats->ram_total_mb;
    if (used_mb == PC_STATS_UNKNOWN) {
        show_percent(tile, PC_STATS_UNKNOWN);
        lv_label_set_text(tile->note, "-- GB");
        return;
    }
    show_percent(tile, (int64_t)used_mb * 100 / total_mb);
    lv_label_set_text_fmt(tile->note, "%d / %d GB", (int)round_to_gb(used_mb), (int)round_to_gb(total_mb));
}

static void show_network(const tile_t *tile, const pc_stats_t *stats)
{
    char text[MONITOR_TEXT_SIZE];
    const char *unit = monitor_format_speed(stats->net_down, text);
    lv_label_set_text(tile->number.value, text);
    lv_label_set_text(tile->number.unit, unit);

    unit = monitor_format_speed(stats->net_up, text);
    lv_label_set_text_fmt(tile->note, "↑%s %s", text, unit);

    const int32_t scale = LV_MAX(stats->net_down_peak, MIN_NET_SCALE);
    const int32_t filled = LV_MAX(stats->net_down, 0);
    lv_obj_set_width(tile->bar, (int64_t)BAR_WIDTH * filled / scale);
}

static void (*const s_show[PC_PART_COUNT])(const tile_t *tile, const pc_stats_t *stats) = {
    [PC_PART_CPU] = show_cpu,
    [PC_PART_GPU] = show_gpu,
    [PC_PART_MEMORY] = show_memory,
    [PC_PART_NETWORK] = show_network,
};

void monitor_overview_create(lv_obj_t *page, uint8_t parts, monitor_tile_cb_t on_clicked)
{
    const char *const names[PC_PART_COUNT] = {"CPU", "GPU", "RAM", "NET"};
    const lv_color_t colors[PC_PART_COUNT] = {
        THEME_COLOR_CPU,
        THEME_COLOR_GPU,
        THEME_COLOR_MEMORY,
        THEME_COLOR_NETWORK,
    };

    s_on_tile_clicked = on_clicked;
    s_parts = parts;
    int32_t index = 0;
    for (pc_part_t part = 0; part < PC_PART_COUNT; part++) {
        if ((parts & (1 << part)) == 0) continue;
        s_tiles[part] = create_tile(page, index, part, names[part], colors[part]);
        index++;
    }
    if (index == 0) {
        lv_obj_center(text_create(page, "Mọi thông số đang tắt trong app", THEME_COLOR_TEXT_DIM));
    }
}

void monitor_overview_refresh(void)
{
    pc_stats_t stats;
    pc_stats_get(&stats);

    for (pc_part_t part = 0; part < PC_PART_COUNT; part++) {
        if ((s_parts & (1 << part)) == 0) continue;
        s_show[part](&s_tiles[part], &stats);
    }
}
