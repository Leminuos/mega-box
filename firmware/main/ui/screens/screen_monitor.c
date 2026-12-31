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
 * @brief Các trang, xếp từ trái sang phải
 */
typedef enum {
    PAGE_OVERVIEW,   /**< Tổng quan */
    PAGE_CPU,        /**< CPU */
    PAGE_GPU,        /**< GPU */
    PAGE_MEMORY,     /**< Bộ nhớ */
    PAGE_NETWORK,    /**< Mạng */
    PAGE_COUNT,      /**< Số trang */
} page_t;

static lv_obj_t *s_pager;
static lv_obj_t *s_dots[PAGE_COUNT];
static uint32_t s_current_page;
static uint32_t s_shown_revision;

static void show_dots(uint32_t current)
{
    s_current_page = current;
    for (uint32_t i = 0; i < PAGE_COUNT; i++) {
        const bool is_current = i == current;
        lv_obj_set_width(s_dots[i], is_current ? DOT_WIDE : DOT_SIZE);
        lv_obj_set_style_bg_color(s_dots[i], is_current ? THEME_COLOR_ACCENT : THEME_COLOR_HANDLE, 0);
    }
}

static void create_dots(lv_obj_t *screen)
{
    lv_obj_t *row = lv_obj_create(screen);
    lv_obj_remove_style_all(row);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, DOT_GAP, 0);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, DOTS_Y);

    for (uint32_t i = 0; i < PAGE_COUNT; i++) {
        s_dots[i] = box_create(row, DOT_SIZE, DOT_SIZE, DOT_SIZE / 2, THEME_COLOR_HANDLE);
    }
    show_dots(PAGE_OVERVIEW);
}

static void on_scrolled(lv_event_t *e)
{
    const int32_t width = lv_obj_get_width(s_pager);
    const int32_t nearest = (lv_obj_get_scroll_x(s_pager) + width / 2) / width;
    const uint32_t page = LV_CLAMP(0, nearest, PAGE_COUNT - 1);
    if (page != s_current_page) {
        show_dots(page);
    }
}

static void on_tile_clicked(uint32_t index)
{
    // Các trang chi tiết xếp cùng thứ tự với các ô, ngay sau trang tổng quan
    lv_tileview_set_tile_by_index(s_pager, PAGE_CPU + index, 0, LV_ANIM_ON);
}

static lv_obj_t *add_page(page_t page)
{
    lv_dir_t direction = LV_DIR_HOR;
    if (page == PAGE_OVERVIEW) {
        direction = LV_DIR_RIGHT;
    } else if (page == PAGE_COUNT - 1) {
        direction = LV_DIR_LEFT;
    }
    lv_obj_t *obj = lv_tileview_add_tile(s_pager, page, 0, direction);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static void create_pager(lv_obj_t *screen)
{
    s_pager = lv_tileview_create(screen);
    lv_obj_set_style_bg_opa(s_pager, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(s_pager, LV_SCROLLBAR_MODE_OFF);

    monitor_overview_create(add_page(PAGE_OVERVIEW), on_tile_clicked);
    monitor_cpu_create(add_page(PAGE_CPU));
    monitor_gpu_create(add_page(PAGE_GPU));
    monitor_memory_create(add_page(PAGE_MEMORY));
    monitor_network_create(add_page(PAGE_NETWORK));
    lv_obj_add_event_cb(s_pager, on_scrolled, LV_EVENT_SCROLL, NULL);
}

static void show_stats(uint32_t revision)
{
    s_shown_revision = revision;
    monitor_overview_refresh();
    monitor_cpu_refresh();
    monitor_gpu_refresh();
    monitor_memory_refresh();
    monitor_network_refresh();
}

static void refresh(lv_timer_t *timer)
{
    const uint32_t revision = pc_stats_get_revision();
    if (revision != s_shown_revision) {
        show_stats(revision);
    }
}

static void on_screen_deleted(lv_event_t *e)
{
    lv_timer_delete(lv_event_get_user_data(e));
}

lv_obj_t *screen_monitor_create(void)
{
    lv_obj_t *screen = screen_create_base();
    create_pager(screen);
    create_dots(screen);

    show_stats(pc_stats_get_revision());
    lv_obj_add_event_cb(screen, on_screen_deleted, LV_EVENT_DELETE, lv_timer_create(refresh, REFRESH_MS, NULL));
    return screen;
}
