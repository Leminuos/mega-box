#include "ui/clock_text.h"

#include <string.h>

#include "core/clock.h"

#define UPDATE_PERIOD_MS    200   /**< Đủ ngắn để không thấy phút đổi trễ */
#define TEXT_SIZE           40    /**< Đủ cho ngày dài nhất, chữ có dấu chiếm tới 3 byte */

static const char *const s_weekdays[] = {
    "CHỦ NHẬT",
    "THỨ HAI",
    "THỨ BA",
    "THỨ TƯ",
    "THỨ NĂM",
    "THỨ SÁU",
    "THỨ BẢY",
};

static lv_subject_t s_time;
static lv_subject_t s_date;
static char s_time_text[TEXT_SIZE];
static char s_date_text[TEXT_SIZE];

static void set_text(lv_subject_t *subject, const char *text)
{
    if (strcmp(lv_subject_get_string(subject), text) == 0) return;
    lv_subject_copy_string(subject, text);
}

static void update(lv_timer_t *timer)
{
    struct tm now;
    if (!clock_get(&now)) return;

    char text[TEXT_SIZE];
    lv_snprintf(text, sizeof(text), "%02d:%02d", now.tm_hour, now.tm_min);
    set_text(&s_time, text);
    lv_snprintf(text, sizeof(text), "%s · %d THG %d", s_weekdays[now.tm_wday], now.tm_mday, now.tm_mon + 1);
    set_text(&s_date, text);
}

void clock_text_start(void)
{
    lv_subject_init_string(&s_time, s_time_text, NULL, sizeof(s_time_text), "--:--");
    lv_subject_init_string(&s_date, s_date_text, NULL, sizeof(s_date_text), "");
    update(NULL);
    lv_timer_create(update, UPDATE_PERIOD_MS, NULL);
}

void clock_text_bind_time(lv_obj_t *label)
{
    lv_label_bind_text(label, &s_time, NULL);
}

void clock_text_bind_date(lv_obj_t *label)
{
    lv_label_bind_text(label, &s_date, NULL);
}
