#include "ui/remote.h"

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "boards/board.h"
#include "core/battery.h"
#include "core/macro_icons.h"
#include "core/macro_keys.h"
#include "core/media_cover.h"
#include "core/notifications.h"
#include "core/settings.h"
#include "core/sound.h"
#include "core/sys_info.h"
#include "core/usb_cdc.h"
#include "protocol/bytes.h"
#include "protocol/link.h"
#include "ui/auto_dim.h"
#include "ui/mirror.h"
#include "ui/quick_panel.h"
#include "ui/screens.h"
#include "ui/toast.h"

#define EVENT_SEND_INFO      BIT0
#define EVENT_SEND_SCREEN    BIT1
#define EVENT_SHOW_SCREEN    BIT2
#define EVENT_PREVIEW_ON     BIT3
#define EVENT_PREVIEW_OFF    BIT4
#define EVENT_SEND_SETTINGS  BIT5
#define EVENT_SET_SETTINGS   BIT6
#define EVENT_REBOOT         BIT7
#define EVENT_FACTORY_RESET  BIT8
#define EVENT_SEND_MACRO     BIT9
#define EVENT_CONFIRMED      BIT10
#define EVENT_NOT_CONFIRMED  BIT11
#define EVENT_MACRO_FAILED   BIT12
#define EVENT_SAVE_MACROS    BIT13
#define EVENT_CHECK_ICONS    BIT14
#define EVENT_SEND_MEDIA     BIT15
#define EVENT_CHECK_COVER    BIT16
#define EVENT_SEND_VOLUME    BIT17
#define EVENT_CLEAR_NOTIFICATIONS BIT18
#define EVENT_ALL            (BIT19 - 1)

#define TASK_STACK           4096
#define TASK_PRIORITY        2     /**< Thấp hơn task LVGL để không làm chậm thao tác chạm */
#define MIRROR_PERIOD_MS     100   /**< Khoảng nghỉ giữa hai lần gửi hình */

#define TOAST_TEXT_SIZE      96
#define MACRO_QUEUE_LENGTH   8     /**< Số lần chạm phím macro chờ gửi nhiều nhất */

#define MEDIA_QUEUE_LENGTH   8     /**< Số lệnh điều khiển nhạc chờ gửi nhiều nhất */
#define MEDIA_COMMAND_SIZE   5

#define SET_VOLUME_SIZE      3

#define CLEAR_NOTIFICATION_SIZE 4

#define OBJECT_MACRO_ICON    1     /**< Loại khối trong OBJECT_REQUEST: biểu tượng macro */
#define OBJECT_COVER         2     /**< Loại khối trong OBJECT_REQUEST: ảnh bìa */
#define OBJECT_REQUEST_SIZE  5

#define BATTERY_UNKNOWN      255
#define INFO_FIXED_SIZE      6
#define VERSION_MAX_LEN      31

// Các công tắc trong SETTINGS, xem docs/protocol.md
#define SWITCH_AUTO_DIM      BIT0
#define SWITCH_STARTUP_SOUND BIT1
#define SWITCH_TOUCH_SOUND   BIT2
#define SWITCH_MUTED         BIT3
#define SWITCH_SILENT        BIT4

typedef struct {
    uint8_t command;
    uint32_t value;
} media_request_t;

static const char *TAG = "remote";

// Vị trí trong bảng là mã màn của giao thức, xem SCREEN trong docs/protocol.md
static const screen_id_t s_screen_codes[] = {
    SCREEN_HOME,
    SCREEN_MONITOR,
    SCREEN_MACRO,
    SCREEN_MEDIA,
    SCREEN_FOCUS,
    SCREEN_ALL_MODES,
    SCREEN_SETTINGS,
    SCREEN_NOTIFICATIONS,
    SCREEN_AUDIO,
    SCREEN_POWER,
    SCREEN_SETTINGS_DISPLAY,
    SCREEN_SETTINGS_SOUND,
    SCREEN_SETTINGS_DOCK,
    SCREEN_SETTINGS_CONNECTION,
    SCREEN_SETTINGS_DEVICE,
};

#define SCREEN_CODE_COUNT    (sizeof(s_screen_codes) / sizeof(s_screen_codes[0]))

static EventGroupHandle_t s_events;
static volatile uint8_t s_requested_code;
static QueueHandle_t s_requested_settings;   // Chỉ giữ SET_SETTINGS mới nhất
static QueueHandle_t s_pressed_macros;       // Mã các phím chưa gửi cho app
static QueueHandle_t s_media_commands;       // Các lệnh điều khiển nhạc chưa gửi cho app
static QueueHandle_t s_requested_volume;     // Payload của SET_VOLUME mới nhất chưa gửi cho app
static msg_type_t s_sent_request;            // Loại yêu cầu gửi gần nhất, chỉ task remote dùng
static uint16_t s_sent_macro;                // Phím gửi gần nhất, chỉ task remote dùng
static volatile uint16_t s_failed_macro;     // Phím mà app báo không chạy được

static uint8_t get_screen_code(screen_id_t screen)
{
    for (size_t code = 0; code < SCREEN_CODE_COUNT; code++) {
        if (s_screen_codes[code] == screen) return code;
    }
    return 0;   // Màn Chờ PC không có mã, box tự chuyển sang Trang chính khi kết nối
}

static void send_info(void)
{
    sys_stats_t stats;
    sys_info_get_stats(&stats);

    const int battery = battery_get_percent();
    const char *version = esp_app_get_description()->version;
    const size_t version_len = strnlen(version, VERSION_MAX_LEN);

    uint8_t payload[INFO_FIXED_SIZE + VERSION_MAX_LEN];
    payload[0] = battery < 0 ? BATTERY_UNKNOWN : battery;
    write_u32(&payload[1], stats.uptime_s);
    payload[5] = version_len;
    memcpy(&payload[INFO_FIXED_SIZE], version, version_len);
    link_send(MSG_INFO, payload, INFO_FIXED_SIZE + version_len);
}

static void send_settings(void)
{
    lvgl_port_lock(0);
    const settings_t settings = *settings_get();
    lvgl_port_unlock();

    uint8_t payload[SETTINGS_PAYLOAD_SIZE] = {0};   // Box chưa có âm báo hết phiên tập trung nên gửi 0
    payload[0] = settings.brightness;
    payload[1] = settings.speaker_volume;
    write_u16(&payload[2], settings.dim_after_s);
    payload[4] = (settings.auto_dim ? SWITCH_AUTO_DIM : 0)
               | (settings.startup_sound ? SWITCH_STARTUP_SOUND : 0)
               | (settings.touch_sound ? SWITCH_TOUCH_SOUND : 0)
               | (settings.muted ? SWITCH_MUTED : 0)
               | (settings.silent ? SWITCH_SILENT : 0);
    payload[5] = settings.notification_chime;
    link_send(MSG_SETTINGS, payload, sizeof(payload));
}

static bool read_settings(const uint8_t *payload, settings_t *settings)
{
    const uint8_t switches = payload[4];

    settings->brightness = payload[0];
    settings->speaker_volume = payload[1];
    settings->dim_after_s = read_u16(&payload[2]);
    settings->auto_dim = switches & SWITCH_AUTO_DIM;
    settings->startup_sound = switches & SWITCH_STARTUP_SOUND;
    settings->touch_sound = switches & SWITCH_TOUCH_SOUND;
    settings->muted = switches & SWITCH_MUTED;
    settings->silent = switches & SWITCH_SILENT;
    settings->notification_chime = payload[5];

    const uint16_t dim_after_s = settings->dim_after_s;
    return settings->brightness <= 100 && settings->speaker_volume <= 100 && payload[5] < CHIME_COUNT &&
           (dim_after_s == 15 || dim_after_s == 30 || dim_after_s == 60 || dim_after_s == 300);
}

static void apply_requested_settings(void *arg)
{
    uint8_t payload[SETTINGS_PAYLOAD_SIZE];
    if (xQueueReceive(s_requested_settings, payload, 0) != pdTRUE) return;

    const settings_t old_settings = *settings_get();
    settings_t settings = old_settings;
    if (!read_settings(payload, &settings)) {
        ESP_LOGW(TAG, "Ignored settings with invalid value");
        xEventGroupSetBits(s_events, EVENT_SEND_SETTINGS);
        return;
    }

    settings_save(&settings);   // Hàm này tự báo cài đặt mới
    auto_dim_wake();
    board_display_set_brightness(settings.brightness);
    sound_apply_settings();

    quick_panel_refresh();
    const screen_id_t screen = screens_get_current();
    if (!quick_panel_is_open() && screens_get_mode(screen) == SCREEN_SETTINGS) {
        screens_show(screen, 0);
    }

    const bool is_unmuted = old_settings.muted && !settings.muted;
    if (settings.notification_chime != old_settings.notification_chime) {
        sound_preview_chime(settings.notification_chime);
    } else if (is_unmuted || settings.speaker_volume != old_settings.speaker_volume) {
        sound_play_touch();   // Cho nghe thử âm lượng vừa chọn
    }
}

static void send_screen(void)
{
    const uint8_t code = get_screen_code(screens_get_current());
    link_send(MSG_SCREEN, &code, sizeof(code));
}

static void show_requested_screen(void *arg)
{
    const uint8_t code = s_requested_code;

    if (code < SCREEN_CODE_COUNT) {
        auto_dim_wake();
        quick_panel_close();
        if (screens_get_current() != s_screen_codes[code]) {
            screens_show(s_screen_codes[code], 0);   // Hàm này tự báo màn mới
            return;
        }
    }
    xEventGroupSetBits(s_events, EVENT_SEND_SCREEN);
}

static void find_macro_name(uint16_t key_id, char *out_name)
{
    strcpy(out_name, "Phím macro");
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        macro_key_t key;
        macro_keys_get(i, &key);
        const bool has_name = key.is_used && key.name[0] != '\0';
        if (has_name && key.id == key_id) {
            strcpy(out_name, key.name);
            return;
        }
    }
}

static void show_macro_toast(const char *status, uint16_t key_id, bool is_error)
{
    char name[MACRO_NAME_MAX_LEN + 1];
    char text[TOAST_TEXT_SIZE];
    find_macro_name(key_id, name);
    snprintf(text, sizeof(text), "%s: %s", status, name);

    lvgl_port_lock(0);
    toast_show(text, is_error);
    lvgl_port_unlock();
}

static const char *get_send_error(msg_type_t request)
{
    switch (request) {
    case MSG_SET_VOLUME:         return "Chưa đổi được âm lượng PC";
    case MSG_CLEAR_NOTIFICATION: return "Chưa xóa được thông báo";
    default:                     return "Chưa gửi được lệnh nhạc";
    }
}

static void show_send_error(msg_type_t request)
{
    lvgl_port_lock(0);
    toast_show(get_send_error(request), true);
    lvgl_port_unlock();
}

static void show_request_result(bool is_confirmed)
{
    if (s_sent_request == MSG_MACRO_PRESS) {
        show_macro_toast(is_confirmed ? "Đã gửi" : "Chưa gửi được", s_sent_macro, !is_confirmed);
    } else if (!is_confirmed) {
        show_send_error(s_sent_request);
    }
}

static void call_in_lvgl_task(lv_async_cb_t callback)
{
    lvgl_port_lock(0);
    lv_async_call(callback, NULL);
    lvgl_port_unlock();
}

static void send_pressed_macros(void)
{
    uint16_t key_id;
    while (xQueueReceive(s_pressed_macros, &key_id, 0) == pdTRUE) {
        uint8_t payload[sizeof(key_id)];
        write_u16(payload, key_id);
        s_sent_request = MSG_MACRO_PRESS;
        s_sent_macro = key_id;
        if (!link_send_request(MSG_MACRO_PRESS, payload, sizeof(payload))) {
            show_macro_toast("Chưa gửi được", key_id, true);
        }
    }
}

static void send_media_commands(void)
{
    media_request_t request;
    while (xQueueReceive(s_media_commands, &request, 0) == pdTRUE) {
        uint8_t payload[MEDIA_COMMAND_SIZE] = {request.command};
        write_u32(&payload[1], request.value);
        s_sent_request = MSG_MEDIA_COMMAND;
        if (!link_send_request(MSG_MEDIA_COMMAND, payload, sizeof(payload))) {
            show_send_error(MSG_MEDIA_COMMAND);
        }
    }
}

static void send_volume(void)
{
    uint8_t payload[SET_VOLUME_SIZE];
    if (xQueueReceive(s_requested_volume, payload, 0) != pdTRUE) return;

    s_sent_request = MSG_SET_VOLUME;
    if (!link_send_request(MSG_SET_VOLUME, payload, sizeof(payload))) {
        show_send_error(MSG_SET_VOLUME);
    }
}

static void clear_notifications(void)
{
    if (!link_is_connected()) {
        notifications_remove(NOTIFICATION_ALL);
        return;
    }

    uint8_t payload[CLEAR_NOTIFICATION_SIZE];
    write_u32(payload, NOTIFICATION_ALL);
    s_sent_request = MSG_CLEAR_NOTIFICATION;
    if (!link_send_request(MSG_CLEAR_NOTIFICATION, payload, sizeof(payload))) {
        show_send_error(MSG_CLEAR_NOTIFICATION);
    }
}

static void request_object(uint8_t kind, uint32_t id)
{
    uint8_t payload[OBJECT_REQUEST_SIZE] = {kind};
    write_u32(&payload[1], id);
    link_send(MSG_OBJECT_REQUEST, payload, sizeof(payload));
}

static void request_missing_cover(void)
{
    media_t media;
    media_get(&media);
    if (media.cover_id != 0 && !media_cover_has(media.cover_id)) {
        request_object(OBJECT_COVER, media.cover_id);
    }
}

static void request_missing_icons(void)
{
    for (size_t i = 0; i < MACRO_KEY_MAX; i++) {
        macro_key_t key;
        macro_keys_get(i, &key);
        const bool has_sent_icon = key.is_used && key.icon_id >= MACRO_ICON_FIRST_SENT;
        if (!has_sent_icon || macro_icons_has(key.icon_id)) continue;

        request_object(OBJECT_MACRO_ICON, key.icon_id);
    }
}

static void restart(bool erase_settings)
{
    lvgl_port_lock(0);   // Giữ luôn tới khi khởi động lại để giao diện không vẽ hay lưu cài đặt nữa
    board_display_off();
    if (erase_settings) {
        settings_erase();
        macro_icons_erase();
    }
    usb_cdc_restart();
}

static void handle_events(EventBits_t events)
{
    if (events & (EVENT_REBOOT | EVENT_FACTORY_RESET)) {
        restart(events & EVENT_FACTORY_RESET);
    }
    if (events & EVENT_SEND_INFO) {
        send_info();
    }
    if (events & EVENT_SET_SETTINGS) {
        call_in_lvgl_task(apply_requested_settings);
    }
    if (events & EVENT_SAVE_MACROS) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(macro_keys_save());
    }
    if (events & EVENT_CHECK_ICONS) {
        request_missing_icons();
    }
    if (events & EVENT_CHECK_COVER) {
        request_missing_cover();
    }
    if (events & EVENT_SEND_SETTINGS) {
        send_settings();
    }
    if (events & EVENT_SEND_SCREEN) {
        send_screen();
    }
    if (events & EVENT_SHOW_SCREEN) {
        call_in_lvgl_task(show_requested_screen);   // Dựng màn trong task LVGL, stack của task này nhỏ
    }
    if (events & EVENT_CONFIRMED) {
        show_request_result(true);
    }
    if (events & EVENT_NOT_CONFIRMED) {
        show_request_result(false);
    }
    if (events & EVENT_MACRO_FAILED) {
        show_macro_toast("PC không chạy được", s_failed_macro, true);
    }
    if (events & EVENT_SEND_MACRO) {
        send_pressed_macros();
    }
    if (events & EVENT_SEND_MEDIA) {
        send_media_commands();
    }
    if (events & EVENT_SEND_VOLUME) {
        send_volume();
    }
    if (events & EVENT_CLEAR_NOTIFICATIONS) {
        clear_notifications();
    }
    if (events & EVENT_PREVIEW_OFF) {
        mirror_stop();
    }
    if (events & EVENT_PREVIEW_ON) {
        lvgl_port_lock(0);
        mirror_start();
        lvgl_port_unlock();
    }
}

static void remote_task(void *arg)
{
    while (true) {
        handle_events(xEventGroupWaitBits(s_events, EVENT_ALL, pdTRUE, pdFALSE, pdMS_TO_TICKS(MIRROR_PERIOD_MS)));
        if (link_is_connected()) {
            mirror_send_changes();
        } else {
            mirror_stop();
        }
    }
}

static void on_get_state(void)
{
    xEventGroupSetBits(s_events, EVENT_SEND_INFO | EVENT_SEND_SETTINGS | EVENT_SEND_SCREEN);
}

static void on_set_settings(const uint8_t *payload)
{
    xQueueOverwrite(s_requested_settings, payload);
    xEventGroupSetBits(s_events, EVENT_SET_SETTINGS);
}

static void on_show_screen(uint8_t code)
{
    s_requested_code = code;
    xEventGroupSetBits(s_events, EVENT_SHOW_SCREEN);
}

static void on_reboot(void)
{
    xEventGroupSetBits(s_events, EVENT_REBOOT);
}

static void on_factory_reset(void)
{
    xEventGroupSetBits(s_events, EVENT_FACTORY_RESET);
}

static void on_set_preview(bool is_on)
{
    xEventGroupClearBits(s_events, EVENT_PREVIEW_ON | EVENT_PREVIEW_OFF);
    xEventGroupSetBits(s_events, is_on ? EVENT_PREVIEW_ON : EVENT_PREVIEW_OFF);
}

static void on_macro_keys_changed(bool needs_save)
{
    xEventGroupSetBits(s_events, needs_save ? EVENT_SAVE_MACROS | EVENT_CHECK_ICONS : EVENT_CHECK_ICONS);
}

static void on_media_changed(void)
{
    xEventGroupSetBits(s_events, EVENT_CHECK_COVER);
}

static void on_macro_result(uint16_t key_id, bool is_done)
{
    if (!is_done) {
        s_failed_macro = key_id;
        xEventGroupSetBits(s_events, EVENT_MACRO_FAILED);
    }
}

static void on_request_done(bool is_confirmed)
{
    xEventGroupSetBits(s_events, is_confirmed ? EVENT_CONFIRMED : EVENT_NOT_CONFIRMED);
}

static void on_settings_saved(void)
{
    xEventGroupSetBits(s_events, EVENT_SEND_SETTINGS);
}

static void on_screen_changed(void)
{
    xEventGroupSetBits(s_events, EVENT_SEND_SCREEN);
}

void remote_init(void)
{
    static StaticEventGroup_t events;
    static StaticQueue_t settings_queue;
    static uint8_t settings_storage[SETTINGS_PAYLOAD_SIZE];
    static StaticQueue_t macro_queue;
    static uint8_t macro_storage[MACRO_QUEUE_LENGTH * sizeof(uint16_t)];
    static StaticQueue_t media_queue;
    static uint8_t media_storage[MEDIA_QUEUE_LENGTH * sizeof(media_request_t)];
    static StaticQueue_t volume_queue;
    static uint8_t volume_storage[SET_VOLUME_SIZE];
    static const link_commands_t commands = {
        .on_get_state = on_get_state,
        .on_set_settings = on_set_settings,
        .on_show_screen = on_show_screen,
        .on_reboot = on_reboot,
        .on_factory_reset = on_factory_reset,
        .on_set_preview = on_set_preview,
        .on_macro_keys_changed = on_macro_keys_changed,
        .on_macro_result = on_macro_result,
        .on_media_changed = on_media_changed,
        .on_request_done = on_request_done,
    };

    s_events = xEventGroupCreateStatic(&events);
    s_requested_settings = xQueueCreateStatic(1, SETTINGS_PAYLOAD_SIZE, settings_storage, &settings_queue);
    s_pressed_macros = xQueueCreateStatic(MACRO_QUEUE_LENGTH, sizeof(uint16_t), macro_storage, &macro_queue);
    s_media_commands = xQueueCreateStatic(MEDIA_QUEUE_LENGTH, sizeof(media_request_t), media_storage, &media_queue);
    s_requested_volume = xQueueCreateStatic(1, SET_VOLUME_SIZE, volume_storage, &volume_queue);
    link_set_commands(&commands);
}

void remote_start(void)
{
    screens_set_on_changed(on_screen_changed);
    settings_set_on_saved(on_settings_saved);
    const BaseType_t created = xTaskCreate(remote_task, "remote", TASK_STACK, NULL, TASK_PRIORITY, NULL);
    ESP_ERROR_CHECK(created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

void remote_info_changed(void)
{
    xEventGroupSetBits(s_events, EVENT_SEND_INFO);
}

void remote_press_macro(uint16_t key_id)
{
    if (xQueueSend(s_pressed_macros, &key_id, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Dropped macro key %u, too many waiting", key_id);
        return;
    }
    xEventGroupSetBits(s_events, EVENT_SEND_MACRO);
}

void remote_control_media(media_command_t command, uint32_t value)
{
    const media_request_t request = {command, value};
    if (xQueueSend(s_media_commands, &request, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Dropped media command %u, too many waiting", request.command);
        return;
    }
    xEventGroupSetBits(s_events, EVENT_SEND_MEDIA);
}

void remote_set_pc_volume(uint8_t percent, bool muted)
{
    const uint8_t payload[SET_VOLUME_SIZE] = {0, percent, muted};   // Kênh 0 là âm lượng tổng
    xQueueOverwrite(s_requested_volume, payload);
    xEventGroupSetBits(s_events, EVENT_SEND_VOLUME);
}

void remote_clear_notifications(void)
{
    xEventGroupSetBits(s_events, EVENT_CLEAR_NOTIFICATIONS);
}
