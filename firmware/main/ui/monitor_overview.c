#include "ui/monitor_overview.h"

#include <stdint.h>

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
#define BAR_WIDTH       (TILE_WIDTH - 2 * TILE_PADDING)
#define BAR_HEIGHT      5    /**< Chiều cao thanh mức, pixel */
#define BAR_RADIUS      3    /**< Bán kính góc thanh mức, pixel */
#define BAR_BOTTOM      10   /**< Khoảng cách từ thanh mức tới đáy ô, pixel */
#define MB_PER_GB       1024
#define BYTES_PER_KB    1024
#define BYTES_PER_MB    (1024 * 1024)
#define MIN_NET_SCALE   BYTES_PER_MB  /**< Tốc độ làm đầy thanh NET ít nhất phải bằng mức này, byte mỗi giây */
#define TEXT_SIZE       16

/**
 * @brief Các phần của một ô thay đổi theo số liệu
 */
typedef struct {
    number_t number;   /**< Số lớn */
    lv_obj_t *note;    /**< Số liệu phụ ở góc phải */
    lv_obj_t *bar;     /**< Phần đã đầy của thanh mức */
} tile_t;

static tile_t s_cpu;
static tile_t s_gpu;
static tile_t s_ram;
static tile_t s_net;
static monitor_tile_cb_t s_on_tile_clicked;

static void on_tile_clicked(lv_event_t *e)
{
    s_on_tile_clicked((uint32_t)(uintptr_t)lv_event_get_user_data(e));
}

static tile_t create_tile(
    lv_obj_t *page,
    int32_t index,
    const char *name,
    const char *note,
    const char *unit,
    lv_color_t color
)
{
    const int32_t x = GRID_X + index % GRID_COLUMNS * (TILE_WIDTH + TILE_GAP);
    const int32_t y = GRID_Y + index / GRID_COLUMNS * (TILE_HEIGHT + TILE_GAP);

    lv_obj_t *card = key_create(page, false, TILE_WIDTH, TILE_HEIGHT);
    lv_obj_set_pos(card, x, y);
    lv_obj_add_event_cb(card, on_tile_clicked, LV_EVENT_CLICKED, (void *)(uintptr_t)index);

    lv_obj_t *name_label = text_create(card, name, color);
    lv_obj_set_style_text_letter_space(name_label, 1, 0);
    lv_obj_set_pos(name_label, TILE_PADDING, HEADER_Y);

    lv_obj_t *note_label = text_create(card, note, THEME_COLOR_TEXT_DIM);
    lv_obj_align(note_label, LV_ALIGN_TOP_RIGHT, -TILE_PADDING, HEADER_Y);

    lv_obj_t *track = box_create(card, BAR_WIDTH, BAR_HEIGHT, BAR_RADIUS, THEME_COLOR_TRACK);
    lv_obj_align(track, LV_ALIGN_BOTTOM_LEFT, TILE_PADDING, -BAR_BOTTOM);

    const number_t number = number_create(card, &manrope_32_extrabold, &manrope_12_bold, unit);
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
    lv_label_set_text(s_net.number.value, text);
    lv_label_set_text(s_net.number.unit, unit);

    unit = format_speed(up, text);
    lv_label_set_text_fmt(s_net.note, "↑%s %s", text, unit);

    const int32_t scale = LV_MAX(peak, MIN_NET_SCALE);
    const int32_t filled = LV_MAX(down, 0);
    lv_obj_set_width(s_net.bar, (int64_t)BAR_WIDTH * filled / scale);
}

void monitor_overview_create(lv_obj_t *page, monitor_tile_cb_t on_clicked)
{
    s_on_tile_clicked = on_clicked;
    s_cpu = create_tile(page, 0, "CPU", "--°C", "%", THEME_COLOR_CPU);
    s_gpu = create_tile(page, 1, "GPU", "--°C", "%", THEME_COLOR_GPU);
    s_ram = create_tile(page, 2, "RAM", "-- GB", "%", THEME_COLOR_MEMORY);
    s_net = create_tile(page, 3, "NET", "↑-- KB/s", "KB/s", THEME_COLOR_NETWORK);
}

void monitor_overview_refresh(void)
{
    pc_stats_t stats;
    pc_stats_get(&stats);

    show_percent(&s_cpu, stats.cpu_percent);
    show_temperature(&s_cpu, stats.cpu_temp);
    show_percent(&s_gpu, stats.gpu_percent);
    show_temperature(&s_gpu, stats.gpu_temp);
    show_ram(stats.ram_used_mb, stats.ram_total_mb);
    show_network(stats.net_down, stats.net_up, stats.net_down_peak);
}
