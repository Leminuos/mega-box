#include "ui/screens/screen_list.h"

#include <stdint.h>
#include <string.h>

#include "core/pc_stats.h"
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
#define REFRESH_MS      200  /**< Đủ ngắn để số mới hiện ngay, chỉ vẽ lại khi số đổi */
#define MB_PER_GB       1024
#define BYTES_PER_KB    1024
#define BYTES_PER_MB    (1024 * 1024)
#define MIN_NET_SCALE   BYTES_PER_MB  /**< Tốc độ làm đầy thanh NET ít nhất phải bằng mức này, byte mỗi giây */
#define TEXT_SIZE       16

/**
 * @brief Các phần của một ô thay đổi theo số liệu
 */
typedef struct {
    lv_obj_t *value;   /**< Số lớn */
    lv_obj_t *unit;    /**< Đơn vị của số lớn */
    lv_obj_t *note;    /**< Số liệu phụ ở góc phải */
    lv_obj_t *bar;     /**< Phần đã đầy của thanh mức */
} tile_t;

static tile_t s_cpu;
static tile_t s_gpu;
static tile_t s_ram;
static tile_t s_net;
static pc_stats_t s_shown;

static void create_value(lv_obj_t *card, const char *unit, tile_t *out_tile)
{
    lv_obj_t *row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(row, UNIT_GAP, 0);
    lv_obj_align(row, LV_ALIGN_LEFT_MID, TILE_PADDING, VALUE_OFFSET_Y);

    out_tile->value = text_create(row, "--", THEME_COLOR_TEXT);
    lv_obj_set_style_text_font(out_tile->value, &manrope_32_extrabold, 0);

    // Hai font chừa chỗ dưới chân chữ khác nhau, dời đơn vị để chân chữ thẳng hàng với số
    out_tile->unit = text_create(row, unit, THEME_COLOR_TEXT_DIM);
    const int32_t unit_offset = manrope_12_bold.base_line - manrope_32_extrabold.base_line;
    lv_obj_set_style_translate_y(out_tile->unit, unit_offset, 0);
}

static tile_t create_tile(
    lv_obj_t *screen,
    int32_t index,
    const char *name,
    const char *note,
    const char *unit,
    lv_color_t color
)
{
    const int32_t x = GRID_X + index % GRID_COLUMNS * (TILE_WIDTH + TILE_GAP);
    const int32_t y = GRID_Y + index / GRID_COLUMNS * (TILE_HEIGHT + TILE_GAP);

    lv_obj_t *card = key_create(screen, false, TILE_WIDTH, TILE_HEIGHT);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(card, x, y);

    lv_obj_t *name_label = text_create(card, name, color);
    lv_obj_set_style_text_letter_space(name_label, 1, 0);
    lv_obj_set_pos(name_label, TILE_PADDING, HEADER_Y);

    lv_obj_t *note_label = text_create(card, note, THEME_COLOR_TEXT_DIM);
    lv_obj_align(note_label, LV_ALIGN_TOP_RIGHT, -TILE_PADDING, HEADER_Y);

    lv_obj_t *track = box_create(card, BAR_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_BOTTOM_LEFT, TILE_PADDING, -BAR_BOTTOM);

    tile_t tile = {
        .note = note_label,
        .bar = box_create(track, 0, BAR_HEIGHT, BAR_RADIUS, color),
    };
    create_value(card, unit, &tile);
    return tile;
}

static void show_percent(const tile_t *tile, int32_t percent)
{
    if (percent == PC_STATS_UNKNOWN) {
        lv_label_set_text(tile->value, "--");
        lv_obj_set_width(tile->bar, 0);
        return;
    }
    lv_label_set_text_fmt(tile->value, "%d", (int)percent);
    lv_obj_set_width(tile->bar, BAR_WIDTH * percent / 100);
}

static void show_temperature(const tile_t *tile, int32_t celsius)
{
    if (celsius == PC_STATS_UNKNOWN) {
        lv_label_set_text(tile->note, "--°C");
        return;
    }
    lv_label_set_text_fmt(tile->note, "%d°C", (int)celsius);
}

static int32_t round_to_gb(int32_t mb)
{
    return (mb + MB_PER_GB / 2) / MB_PER_GB;
}

static void show_ram(int32_t used_mb, int32_t total_mb)
{
    if (used_mb == PC_STATS_UNKNOWN) {
        show_percent(&s_ram, PC_STATS_UNKNOWN);
        lv_label_set_text(s_ram.note, "-- GB");
        return;
    }
    show_percent(&s_ram, (int64_t)used_mb * 100 / total_mb);
    lv_label_set_text_fmt(s_ram.note, "%d / %d GB", (int)round_to_gb(used_mb), (int)round_to_gb(total_mb));
}

// Ghi số vào out_text (TEXT_SIZE byte) và trả về đơn vị
static const char *format_speed(int32_t bytes, char *out_text)
{
    if (bytes == PC_STATS_UNKNOWN) {
        lv_strcpy(out_text, "--");
        return "KB/s";
    }
    if (bytes < 1000 * BYTES_PER_KB) {
        lv_snprintf(out_text, TEXT_SIZE, "%d", (int)(bytes / BYTES_PER_KB));
        return "KB/s";
    }

    const int32_t tenths = ((int64_t)bytes * 10 + BYTES_PER_MB / 2) / BYTES_PER_MB;
    if (tenths < 1000) {
        lv_snprintf(out_text, TEXT_SIZE, "%d,%d", (int)(tenths / 10), (int)(tenths % 10));
    } else {
        lv_snprintf(out_text, TEXT_SIZE, "%d", (int)(tenths / 10));   // Từ 100 MB/s bỏ phần lẻ cho vừa ô
    }
    return "MB/s";
}

static void show_network(int32_t down, int32_t up, int32_t peak)
{
    char text[TEXT_SIZE];
    const char *unit = format_speed(down, text);
    lv_label_set_text(s_net.value, text);
    lv_label_set_text(s_net.unit, unit);

    unit = format_speed(up, text);
    lv_label_set_text_fmt(s_net.note, "↑%s %s", text, unit);

    const int32_t scale = LV_MAX(peak, MIN_NET_SCALE);
    const int32_t filled = LV_MAX(down, 0);
    lv_obj_set_width(s_net.bar, (int64_t)BAR_WIDTH * filled / scale);
}

static void show_stats(const pc_stats_t *stats)
{
    s_shown = *stats;
    show_percent(&s_cpu, stats->cpu_percent);
    show_temperature(&s_cpu, stats->cpu_temp);
    show_percent(&s_gpu, stats->gpu_percent);
    show_temperature(&s_gpu, stats->gpu_temp);
    show_ram(stats->ram_used_mb, stats->ram_total_mb);
    show_network(stats->net_down, stats->net_up, stats->net_down_peak);
}

static void refresh(lv_timer_t *timer)
{
    pc_stats_t stats;
    pc_stats_get(&stats);
    if (memcmp(&stats, &s_shown, sizeof(stats)) != 0) {
        show_stats(&stats);
    }
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_monitor_create(void)
{
    lv_obj_t *screen = screen_create_base();
    s_cpu = create_tile(screen, 0, "CPU", "--°C", "%", THEME_COLOR_CPU);
    s_gpu = create_tile(screen, 1, "GPU", "--°C", "%", THEME_COLOR_GPU);
    s_ram = create_tile(screen, 2, "RAM", "-- GB", "%", THEME_COLOR_MEMORY);
    s_net = create_tile(screen, 3, "NET", "↑-- KB/s", "KB/s", THEME_COLOR_NETWORK);

    pc_stats_t stats;
    pc_stats_get(&stats);
    show_stats(&stats);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, lv_timer_create(refresh, REFRESH_MS, NULL));
    return screen;
}
