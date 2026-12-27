#include "core/battery.h"

#include "esp_check.h"
#include "esp_log.h"

#include "boards/board.h"

#define PERCENT_STEP    10   /**< Khoảng cách giữa hai mức trong s_curve_mv */
#define FILTER_WEIGHT   4    /**< Mỗi lần đo mới đóng góp 1/4 vào giá trị lọc */

static const char *TAG = "battery";

static volatile int s_last_percent = -1;

// Điện áp gần đúng của pin Li-ion 1 cell ở mức 0, 10, ... 100%
static const int s_curve_mv[] = {3300, 3690, 3730, 3770, 3800, 3840, 3870, 3950, 4020, 4110, 4200};

#define CURVE_LAST  ((int)(sizeof(s_curve_mv) / sizeof(s_curve_mv[0])) - 1)   /**< Chỉ số của mức 100% */

static int mv_to_percent(int mv)
{
    if (mv <= s_curve_mv[0]) {
        return 0;
    }
    for (int i = 1; i <= CURVE_LAST; i++) {
        if (mv < s_curve_mv[i]) {
            // Nội suy tuyến tính giữa hai mức liền nhau
            const int low = s_curve_mv[i - 1];
            return (i - 1) * PERCENT_STEP + (mv - low) * PERCENT_STEP / (s_curve_mv[i] - low);
        }
    }
    return 100;
}

esp_err_t battery_read_percent(int *out_percent)
{
    static int s_filtered_mv;

    int mv;
    ESP_RETURN_ON_ERROR(board_read_battery_mv(&mv), TAG, "Cannot read battery voltage");

    if (s_last_percent < 0) {
        s_filtered_mv = mv;
    } else {
        s_filtered_mv += (mv - s_filtered_mv) / FILTER_WEIGHT;
    }

    const int percent = mv_to_percent(s_filtered_mv);
    if (percent != s_last_percent) {
        ESP_LOGI(TAG, "%d mV, %d%%", s_filtered_mv, percent);
        s_last_percent = percent;
    }
    *out_percent = percent;
    return ESP_OK;
}

int battery_get_percent(void)
{
    return s_last_percent;
}
