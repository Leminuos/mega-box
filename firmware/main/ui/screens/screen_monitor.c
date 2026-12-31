#include "ui/screens/screen_list.h"

#include <stdbool.h>
#include <stdint.h>

#include "core/pc_stats.h"
#include "ui/monitor_cpu.h"
#include "ui/monitor_gpu.h"
#include "ui/monitor_memory.h"
#include "ui/monitor_network.h"
#include "ui/monitor_overview.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#define DOTS_Y          210   /**< Mép trên của hàng chấm chỉ trang, pixel */
#define DOT_SIZE        6     /**< Cạnh của chấm, pixel */
#define DOT_WIDE        16    /**< Chiều ngang chấm của trang đang xem, pixel */
#define DOT_GAP         5     /**< Khoảng cách giữa hai chấm, pixel */
#define REFRESH_MS      200   /**< Chu kỳ xem có số liệu mới hay không, mili giây */

/**
 * @brief Trang chi tiết của một thông số
 */
typedef struct {
    void (*create)(lv_obj_t *page);   /**< Tạo nội dung trang */
    void (*refresh)(void);            /**< Hiện số liệu mới nhất */
} detail_t;

static const detail_t s_details[PC_PART_COUNT] = {
    [PC_PART_CPU] = {monitor_cpu_create, monitor_cpu_refresh},
    [PC_PART_GPU] = {monitor_gpu_create, monitor_gpu_refresh},
    [PC_PART_MEMORY] = {monitor_memory_create, monitor_memory_refresh},
    [PC_PART_NETWORK] = {monitor_network_create, monitor_network_refresh},
};

static lv_obj_t *s_pager;
static lv_obj_t *s_dot_row;
static uint8_t s_parts;           // Thông số đang có trang
static uint32_t s_page_count;     // Gồm cả trang tổng quan
static uint32_t s_current_page;   // 0 là trang tổng quan, sau đó là các thông số đang bật
static uint32_t s_shown_revision;

static bool has_part(pc_part_t part)
{
    return (s_parts & (1 << part)) != 0;
}

static uint32_t find_page(pc_part_t part)
{
    uint32_t page = 1;
    for (pc_part_t i = 0; i < part; i++) {
        if (has_part(i)) page++;
    }
    return page;
}

static void show_dots(uint32_t current)
{
    s_current_page = current;
    for (uint32_t i = 0; i < s_page_count; i++) {
        const bool is_current = i == current;
        lv_obj_t *dot = lv_obj_get_child(s_dot_row, i);
        lv_obj_set_width(dot, is_current ? DOT_WIDE : DOT_SIZE);
        lv_obj_set_style_bg_color(dot, is_current ? THEME_COLOR_ACCENT : THEME_COLOR_HANDLE, 0);
    }
}

static void create_dots(lv_obj_t *screen)
{
    s_dot_row = lv_obj_create(screen);
    lv_obj_remove_style_all(s_dot_row);
    lv_obj_remove_flag(s_dot_row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(s_dot_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(s_dot_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(s_dot_row, DOT_GAP, 0);
    lv_obj_align(s_dot_row, LV_ALIGN_TOP_MID, 0, DOTS_Y);

    for (uint32_t i = 0; i < s_page_count; i++) {
        box_create(s_dot_row, DOT_SIZE, DOT_SIZE, DOT_SIZE / 2, THEME_COLOR_HANDLE);
    }
    show_dots(0);
}

static void on_scrolled(lv_event_t *e)
{
    const int32_t width = lv_obj_get_width(s_pager);
    const int32_t nearest = (lv_obj_get_scroll_x(s_pager) + width / 2) / width;
    const uint32_t page = LV_CLAMP(0, nearest, (int32_t)s_page_count - 1);
    if (page != s_current_page) {
        show_dots(page);
    }
}

static void on_tile_clicked(pc_part_t part)
{
    lv_tileview_set_tile_by_index(s_pager, find_page(part), 0, LV_ANIM_ON);
}

static lv_obj_t *add_page(void)
{
    lv_obj_t *page = lv_tileview_add_tile(s_pager, s_page_count, 0, LV_DIR_HOR);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    s_page_count++;
    return page;
}

static void create_pager(lv_obj_t *screen)
{
    s_pager = lv_tileview_create(screen);
    lv_obj_remove_flag(s_pager, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_bg_opa(s_pager, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(s_pager, LV_SCROLLBAR_MODE_OFF);

    s_page_count = 0;
    monitor_overview_create(add_page(), s_parts, on_tile_clicked);
    for (pc_part_t part = 0; part < PC_PART_COUNT; part++) {
        if (has_part(part)) {
            s_details[part].create(add_page());
        }
    }
    lv_obj_add_event_cb(s_pager, on_scrolled, LV_EVENT_SCROLL, NULL);
}

static void create_pages(lv_obj_t *screen, uint8_t parts)
{
    s_parts = parts;
    create_pager(screen);
    create_dots(screen);
}

static uint8_t get_enabled_parts(void)
{
    pc_info_t info;
    pc_stats_get_info(&info);
    return info.parts;
}

static void show_stats(void)
{
    s_shown_revision = pc_stats_get_revision();
    monitor_overview_refresh();
    for (pc_part_t part = 0; part < PC_PART_COUNT; part++) {
        if (has_part(part)) {
            s_details[part].refresh();
        }
    }
}

static void refresh(lv_timer_t *timer)
{
    if (pc_stats_get_revision() == s_shown_revision) return;

    const uint8_t parts = get_enabled_parts();
    if (parts != s_parts) {
        lv_obj_delete(s_pager);
        lv_obj_delete(s_dot_row);
        create_pages(lv_timer_get_user_data(timer), parts);
    }
    show_stats();
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_monitor_create(void)
{
    lv_obj_t *screen = screen_create_base();
    create_pages(screen, get_enabled_parts());
    show_stats();

    lv_timer_t *timer = lv_timer_create(refresh, REFRESH_MS, screen);
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, timer);
    return screen;
}
